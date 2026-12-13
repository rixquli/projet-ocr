
#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct LinkedListNode
{
    char *data;
    struct LinkedListNode *next;
} LinkedListNode;

typedef struct
{
    LinkedListNode *head;
    LinkedListNode *tail;
    size_t length;
    size_t max_length;
} LinkedList;

LinkedList *linked_list_new(size_t max_length);

int linked_list_add_last(LinkedList *list, const char *data);

int linked_list_remove(LinkedList *list, const char *data);

int linked_list_contains(const LinkedList *list, const char *data);

void linked_list_free(LinkedList *list);

void linked_list_print(const LinkedList *list);

#endif
