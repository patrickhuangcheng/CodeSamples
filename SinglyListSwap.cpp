// SinglyListSwap.cpp : This file contains the 'main' function. Program execution begins and ends there.
//
/*Swapping Nodes
We expect this question to take approximately 20-40 minutes.
Write a function to swap two nodes in a singly-linked list.
Assume you do not have access to the data component of the elements (and thus you cannot just swap the data).

Below is an example of a possible Node data type.  You may use this definition or another of your choosing.
struct Node
{
	  Node* next;
	  Data data;
};

*/

#include <iostream>

struct Node
{
	Node* next;
	int data;
};

void printList(Node* node)
{
	while (node != NULL)
	{
		printf(("%d%s"), node->data, (node->next) ? "->" : " ");
		node = node->next;
	}
}

void push(Node** head_ref, int new_data)
{
	Node* new_node = new Node();
	new_node->data = new_data;
	new_node->next = (*head_ref);

	// the head_ref points the new one.
	(*head_ref) = new_node;
}

void swapNodes(Node** head_ref, int x, int y)
{
	if (x == y)
	{
		return;
	}

	// Finding curX and the previous one
	Node *preX = NULL, *curX = *head_ref;
	while (curX && curX->data != x)
	{
		preX = curX;
		curX = curX->next;
	}

	// Finding curY and the previous one
	Node *preY = NULL, *curY = *head_ref;
	while (curY && curY->data != y)
	{
		preY = curY;
		curY = curY->next;
	}

	if (curX == NULL || curY == NULL)
	{
		return;
	}

	// when x is NOT the head of linked list
	if (preX != NULL)
	{
		preX->next = curY;
	}
	else
	{
		*head_ref = curY;
	}

	// when y is NOT the head of linked list
	if (preY != NULL)
	{
		preY->next = curX;
	}
	else
	{
		*head_ref = curX;
	}

	// Swap next pointers
	Node* temp = curY->next;
	curY->next = curX->next;
	curX->next = temp;
}

int main()
{
	Node* start = NULL;

	/* The constructed linked list is:
	1->2->3->4->5->6->7 */
	push(&start, 7);
	push(&start, 6);
	push(&start, 5);
	push(&start, 4);
	push(&start, 3);
	push(&start, 2);
	push(&start, 1);

	std::cout << "Linked list before swapNodes():";
	printList(start);
	std::cout << std::endl;

	swapNodes(&start, 2, 3);

	std::cout << "\nLinked list after swapNodes() ";
	printList(start);

	return 0;
}
