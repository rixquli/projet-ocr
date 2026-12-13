
#include "linked-list.h"
#include <stdio.h>

LinkedList *linked_list_new(size_t max_length)
{
    LinkedList *list = calloc(1, sizeof(LinkedList));

    if (!list)
    {
        return NULL;
    }

    list->max_length = max_length;
    return list;
}

int linked_list_add_last(LinkedList *list, const char *data)
{
    if (!list || !data || list->length >= list->max_length)
    {
        return 0;
    }

    LinkedListNode *node = malloc(sizeof(LinkedListNode));

    if (!node)
    {
        return 0;
    }

    node->data = malloc(strlen(data) + 1);

    if (!node->data)
    {
        free(node);
        return 0;
    }

    strcpy(node->data, data);
    node->next = NULL;

    if (!list->head)
    {
        list->head = node;
        list->tail = node;
    }
    else
    {
        list->tail->next = node;
        list->tail = node;
    }

    list->length++;

    return 1;
}

int linked_list_remove(LinkedList *list, const char *data)
{
    if (!list || !data)
    {
        return 0;
    }

    LinkedListNode *current = list->head;
    LinkedListNode *previous = NULL;

    while (current)
    {
        if (strcmp(current->data, data) == 0)
        {

            if (previous)
                previous->next = current->next;
            else
                list->head = current->next;

            if (list->tail == current)
                list->tail = previous;

            free(current->data);
            free(current);

            list->length--;

            return 1;
        }

        previous = current;
        current = current->next;
    }

    return 0;
}

void linked_list_free(LinkedList *list)
{
    if (!list)
        return;

    LinkedListNode *current = list->head;

    while (current)
    {
        LinkedListNode *next = current->next;

        free(current->data);
        free(current);

        current = next;
    }

    free(list);
}

void linked_list_print(const LinkedList *list)
{
    if (!list)
    {
        printf("(null list)\n");
        return;
    }

    printf("[%zu/%zu] ", list->length, list->max_length);

    const LinkedListNode *current = list->head;

    while (current)
    {
        printf("\"%s\" -> ", current->data);
        current = current->next;
    }

    printf("NULL\n");
}