// PointRecTest.cpp : This file contains the 'main' function. Program execution begins and ends there.
//
/*Distance from a Rectangle
We expect this question to take approximately 20-40 minutes.
Write a function that tests if a point falls within a specified distance (“dist”) of any part of a solid, 2D rectangle.
The rectangle is specified by the bottom left corner, a width, and a height.

*/

#include <iostream>
#include <string>
#include <exception>

struct Point
{
	float x;
	float y;
};

struct Rectangle
{
	Point bottomLeft;
	float width;
	float height;
};

bool IsPointWithinDistOfRectangle(const Rectangle& rect, const Point& point, float dist)
{
	float testX = point.x;
	float testY = point.y;

	//Detection
	if (point.x < rect.bottomLeft.x)
	{
		testX = rect.bottomLeft.x; // left edge
	}
	else if (point.x > rect.bottomLeft.x + rect.width)
	{
		testX = rect.bottomLeft.x + rect.width; // right edge
	}

	if (point.y > rect.bottomLeft.y + rect.height)
	{
		testY = rect.bottomLeft.y + rect.height; // top edge
	}
	else if (point.y < rect.bottomLeft.y)
	{
		testY = rect.bottomLeft.y; // bottom edge
	}

	//Comparsion
	float distX = point.x - testX;
	float distY = point.y - testY;

	//Decision
	float distanceSqr = (distX * distX) + (distY * distY);
	float distSqr = dist * dist;
	if (distanceSqr <= distSqr)
	{
		return true;
	}
	return false;
}

float GetFloatFromInput(const std::string& Name = "Float")
{
	printf("Please input %s\n", Name.c_str());

	float num;

	// make failbit to throw exception
	std::cin.exceptions(std::ios::failbit);

	try
	{
		std::cin >> num;
		// 		printf("input %s as %f \n \n", Name.c_str(), num);
	}
	catch (std::ios_base::failure& fb)
	{
		std::cout << "Exception:" << fb.what() << std::endl;
		std::cin.clear();
	}
	return num;
}

int main()
{
	//     std::cout << "Hello World!\n";

	Rectangle rect;
	rect.bottomLeft.x = GetFloatFromInput("Rect bottomLeft x");
	rect.bottomLeft.y = GetFloatFromInput("Rect bottomLeft y");
	rect.width = GetFloatFromInput("Rect width");
	rect.height = GetFloatFromInput("Rect height");

	printf("Rect BottomLeft x=%f, y=%f ", rect.bottomLeft.x, rect.bottomLeft.y);
	printf("Rect width=%f, height=%f\n\n", rect.width, rect.height);

	Point point;
	point.x = GetFloatFromInput("XAxis");
	point.y = GetFloatFromInput("YAxis");

	printf("Point x=%f, y=%f \n\n", point.x, point.y);

	float dist = GetFloatFromInput("Dist");
	printf("dist = %f \n\n", dist);

	if (IsPointWithinDistOfRectangle(rect, point, dist))
	{
		std::cout << "The point is within the dist of rectangle" << std::endl;
	}
	else
	{
		std::cout << "The point is NOT within the dist of rectangle" << std::endl;
	}

	return 0;
}
