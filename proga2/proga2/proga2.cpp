#include "pch.h"

using namespace System;
using namespace System::Collections::Generic;
using namespace System::IO;

public interface class IPrintable { void Print(); };

public ref class Shape abstract {
public:
    virtual double Area() abstract;
    virtual double Perimeter() abstract;
    virtual void Print() { Console::WriteLine("{0}", ToString()); }
    virtual String^ ToString() override {
        return String::Format("Shape: A={0:F2}, P={1:F2}", Area(), Perimeter());
    }

    // Методы для сериализации/десериализации
    virtual String^ Serialize() abstract;
    static Shape^ Deserialize(String^ line);
};

public ref class Circle sealed : public Shape, public IPrintable {
    double r;
public:
    Circle(double r) {
        if (r <= 0) throw gcnew ArgumentOutOfRangeException("r");
        this->r = r;
    }
    virtual double Area() override { return Math::PI * r * r; }
    virtual double Perimeter() override { return 2 * Math::PI * r; }
    virtual String^ ToString() override {
        return String::Format("Circle(r={0:F2}) A={1:F2} P={2:F2}", r, Area(), Perimeter());
    }
    virtual void Print() override { Shape::Print(); }
    virtual String^ Serialize() override {
        return String::Format("Circle;{0}", r);
    }
};

public ref class Rectangle sealed : public Shape, public IPrintable {
    double w, h;
public:
    Rectangle(double w, double h) {
        if (w <= 0 || h <= 0) throw gcnew ArgumentOutOfRangeException();
        this->w = w; this->h = h;
    }
    virtual double Area() override { return w * h; }
    virtual double Perimeter() override { return 2 * (w + h); }
    virtual String^ ToString() override {
        return String::Format("Rectangle({0:F2}*{1:F2}) A={2:F2} P={3:F2}", w, h, Area(), Perimeter());
    }
    virtual void Print() override { Shape::Print(); }
    virtual String^ Serialize() override {
        return String::Format("Rectangle;{0};{1}", w, h);
    }
};

public ref class Triangle sealed : public Shape, public IPrintable {
    double a, b, c;
public:
    Triangle(double a, double b, double c) {
        if (a <= 0 || b <= 0 || c <= 0) throw gcnew ArgumentOutOfRangeException();
        if (a + b <= c || a + c <= b || b + c <= a)
            throw gcnew ArgumentException("Triangle inequality");
        this->a = a; this->b = b; this->c = c;
    }
    virtual double Perimeter() override { return a + b + c; }
    virtual double Area() override {
        double p = Perimeter() / 2.0;
        return Math::Sqrt(p * (p - a) * (p - b) * (p - c)); // Герон
    }
    virtual String^ ToString() override {
        return String::Format("Triangle({0},{1},{2}) A={3:F2} P={4:F2}", a, b, c, Area(), Perimeter());
    }
    virtual void Print() override { Shape::Print(); }
    virtual String^ Serialize() override {
        return String::Format("Triangle;{0};{1};{2}", a, b, c);
    }
};

// Реализация статического метода Deserialize
Shape^ Shape::Deserialize(String^ line) {
    if (String::IsNullOrEmpty(line))
        throw gcnew ArgumentException("Пусто");

    array<String^>^ parts = line->Split(';');

    if (parts->Length == 0)
        throw gcnew ArgumentException("Неправильный формат");

    String^ type = parts[0];

    try {
        if (type == "Circle" && parts->Length == 2) {
            double r = Double::Parse(parts[1]);
            return gcnew Circle(r);
        }
        else if (type == "Rectangle" && parts->Length == 3) {
            double w = Double::Parse(parts[1]);
            double h = Double::Parse(parts[2]);
            return gcnew Rectangle(w, h);
        }
        else if (type == "Triangle" && parts->Length == 4) {
            double a = Double::Parse(parts[1]);
            double b = Double::Parse(parts[2]);
            double c = Double::Parse(parts[3]);
            return gcnew Triangle(a, b, c);
        }
        else {
            throw gcnew ArgumentException(String::Format("Ошибка: {0}", type));
        }
    }
    catch (FormatException^) {
        throw gcnew ArgumentException("Неправильный формат: " + line);
    }
}

int main(array<System::String^>^ args)
{
    List<Shape^>^ shapes = gcnew List<Shape^>();
    shapes->Add(gcnew Circle(5.0));
    shapes->Add(gcnew Rectangle(4.0, 6.0));
    shapes->Add(gcnew Triangle(3.0, 4.0, 5.0));
    shapes->Add(gcnew Circle(2.5));
    shapes->Add(gcnew Rectangle(3.0, 3.0));
    shapes->Add(gcnew Triangle(5.0, 5.0, 5.0));
    double totalArea = 0.0;
    double totalPerimeter = 0.0;
    for each (Shape ^ shape in shapes) {
        shape->Print();
        totalArea += shape->Area();
        totalPerimeter += shape->Perimeter();
    }
    Console::WriteLine("\nСуммарные характеристики");
    Console::WriteLine("Общая площадь: {0:F2}", totalArea);
    Console::WriteLine("Общий периметр: {0:F2}", totalPerimeter);
    Console::WriteLine("\nТреугольники");
    int triangleCount = 0;
    double totalTriangleArea = 0.0;
    for each (Shape ^ shape in shapes) {
        Triangle^ triangle = dynamic_cast<Triangle^>(shape);
        if (triangle != nullptr) {
            triangleCount++;
            totalTriangleArea += triangle->Area();
            Console::WriteLine("Найден треугольник: {0}", triangle);
        }
    }
    if (triangleCount > 0) {
        double averageTriangleArea = totalTriangleArea / triangleCount;
        Console::WriteLine("Количество треугольников: {0}", triangleCount);
        Console::WriteLine("Средняя площадь треугольников: {0:F2}", averageTriangleArea);
    }
    else {
        Console::WriteLine("Треугольники не найдены");
    }
    Console::WriteLine("\nСериализация в файл");
    String^ filename = "shapes.txt";
    StreamWriter^ writer = gcnew StreamWriter(filename);
    for each (Shape ^ shape in shapes) {
        writer->WriteLine(shape->Serialize());
    }
    writer->Close();
    Console::WriteLine("Коллекция сохранена в файл: {0}", filename);

    Console::WriteLine("\nДесериализация из файла");
    List<Shape^>^ loadedShapes = gcnew List<Shape^>();
    StreamReader^ reader = gcnew StreamReader(filename);

    String^ line;
    while ((line = reader->ReadLine()) != nullptr) {
        try {
            Shape^ loadedShape = Shape::Deserialize(line);
            loadedShapes->Add(loadedShape);
            Console::WriteLine("Успешно загружено: {0}", loadedShape);
        }
        catch (Exception^ e) {
            Console::WriteLine("Ошибка: {0}", e->Message);
        }
    }
    reader->Close();
    return 0;
}