#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 100

/* Each task is a node in the linked list. */
struct Task
{
    int id;
    char title[100];
    int priority;              /* 1 = High, 2 = Medium, 3 = Low */
    int completed;             /* 0 = Pending, 1 = Completed */
    struct Task *next;
};

/* Stores information needed to undo an operation. */
struct Undo
{
    int type;                  /* 1 = Add, 2 = Delete, 3 = Complete */
    struct Task task;
};

struct Task *head = NULL;
struct Task *priorityQueue[MAX]; /* Stores pointers to pending tasks */
int queueSize = 0;

struct Undo stack[MAX];
int top = -1;
int nextId = 1;

/* Add a pending task to the priority queue.
   Smaller priority number means higher priority. */
int enqueuePriority(struct Task *task)
{
    int i;

    if (queueSize == MAX)
        return 0;

    i = queueSize - 1;

    while (i >= 0 && priorityQueue[i]->priority > task->priority)
    {
        priorityQueue[i + 1] = priorityQueue[i];
        i--;
    }

    priorityQueue[i + 1] = task;
    queueSize++;
    return 1;
}

/* Remove a task from the priority queue using its ID. */
void removePriority(int id)
{
    int i, j;

    for (i = 0; i < queueSize; i++)
    {
        if (priorityQueue[i]->id == id)
        {
            for (j = i; j < queueSize - 1; j++)
                priorityQueue[j] = priorityQueue[j + 1];

            queueSize--;
            return;
        }
    }
}

/* Push an operation onto the undo stack. */
int push(int type, struct Task task)
{
    if (top == MAX - 1)
    {
        printf("Undo history is full!\n");
        return 0;
    }

    top++;
    stack[top].type = type;
    stack[top].task = task;
    stack[top].task.next = NULL;
    return 1;
}

/* Search for a task by its ID. */
struct Task *findTask(int id)
{
    struct Task *temp = head;

    while (temp != NULL)
    {
        if (temp->id == id)
            return temp;

        temp = temp->next;
    }

    return NULL;
}

/* Add a new task. */
void addTask(void)
{
    struct Task *newTask;
    int priority;

    newTask = (struct Task *)malloc(sizeof(struct Task));

    if (newTask == NULL)
    {
        printf("Memory allocation failed!\n");
        return;
    }

    printf("Enter task title: ");
    scanf(" %99[^\n]", newTask->title);

    printf("Choose priority (1 = High, 2 = Medium, 3 = Low): ");
    scanf("%d", &priority);

    if (priority < 1 || priority > 3)
    {
        printf("Invalid priority!\n");
        free(newTask);
        return;
    }

    newTask->id = nextId++;
    newTask->priority = priority;
    newTask->completed = 0;
    newTask->next = NULL;

    if (queueSize == MAX)
    {
        printf("Priority queue is full!\n");
        free(newTask);
        return;
    }

    if (!push(1, *newTask))
    {
        free(newTask);
        return;
    }

    newTask->next = head;
    head = newTask;
    enqueuePriority(newTask);

    printf("Task added successfully! ID: %d\n", newTask->id);
}

/* Display pending tasks in priority order, followed by completed tasks. */
void displayTasks(void)
{
    struct Task *temp;
    int i;

    if (head == NULL)
    {
        printf("No tasks available.\n");
        return;
    }

    printf("\n--- PENDING TASKS (PRIORITY ORDER) ---\n");

    if (queueSize == 0)
        printf("No pending tasks.\n");

    for (i = 0; i < queueSize; i++)
    {
        temp = priorityQueue[i];
        printf("ID: %d | %s | Priority: ", temp->id, temp->title);

        if (temp->priority == 1)
            printf("High\n");
        else if (temp->priority == 2)
            printf("Medium\n");
        else
            printf("Low\n");
    }

    printf("\n--- COMPLETED TASKS ---\n");
    temp = head;

    while (temp != NULL)
    {
        if (temp->completed == 1)
            printf("ID: %d | %s | Completed\n", temp->id, temp->title);

        temp = temp->next;
    }
}

/* Mark any task as completed. */
void completeTask(void)
{
    int id;
    struct Task *task;
    struct Task oldTask;

    printf("Enter task ID to complete: ");
    scanf("%d", &id);

    task = findTask(id);

    if (task == NULL)
    {
        printf("Task not found!\n");
        return;
    }

    if (task->completed == 1)
    {
        printf("Task is already completed.\n");
        return;
    }

    oldTask = *task;
    oldTask.next = NULL;

    if (!push(3, oldTask))
        return;

    task->completed = 1;
    removePriority(id);

    printf("Task marked as completed!\n");
}

/* Delete a task from the linked list and priority queue. */
void deleteTask(void)
{
    int id;
    struct Task *temp = head;
    struct Task *prev = NULL;
    struct Task oldTask;

    printf("Enter task ID to delete: ");
    scanf("%d", &id);

    while (temp != NULL && temp->id != id)
    {
        prev = temp;
        temp = temp->next;
    }

    if (temp == NULL)
    {
        printf("Task not found!\n");
        return;
    }

    oldTask = *temp;
    oldTask.next = NULL;

    if (!push(2, oldTask))
        return;

    if (temp->completed == 0)
        removePriority(id);

    if (prev == NULL)
        head = temp->next;
    else
        prev->next = temp->next;

    free(temp);
    printf("Task deleted successfully!\n");
}

/* Undo the most recent Add, Delete, or Complete operation. */
void undoOperation(void)
{
    struct Undo last;
    struct Task *temp;
    struct Task *newTask;

    if (top == -1)
    {
        printf("Nothing to undo!\n");
        return;
    }

    last = stack[top];

    if (last.type == 1) /* Undo Add: remove the added task. */
    {
        temp = head;

        if (temp != NULL && temp->id == last.task.id)
        {
            head = temp->next;
        }
        else
        {
            while (temp != NULL && temp->id != last.task.id)
                temp = temp->next;

            if (temp == NULL)
            {
                printf("Unable to undo add operation.\n");
                return;
            }

            /* Find the previous node to unlink the task. */
            {
                struct Task *prev = head;
                while (prev->next != temp)
                    prev = prev->next;
                prev->next = temp->next;
            }
        }

        if (last.task.completed == 0)
            removePriority(last.task.id);

        free(temp);
    }
    else if (last.type == 2) /* Undo Delete: restore the deleted task. */
    {
        newTask = (struct Task *)malloc(sizeof(struct Task));

        if (newTask == NULL)
        {
            printf("Memory allocation failed. Undo was not completed.\n");
            return;
        }

        *newTask = last.task;
        newTask->next = head;

        if (newTask->completed == 0 && queueSize == MAX)
        {
            free(newTask);
            printf("Priority queue is full. Undo was not completed.\n");
            return;
        }

        head = newTask;

        if (newTask->completed == 0)
            enqueuePriority(newTask);
    }
    else if (last.type == 3) /* Undo Complete: make task pending again. */
    {
        temp = findTask(last.task.id);

        if (temp == NULL)
        {
            printf("Unable to undo completion.\n");
            return;
        }

        if (queueSize == MAX)
        {
            printf("Priority queue is full. Undo was not completed.\n");
            return;
        }

        temp->completed = 0;
        enqueuePriority(temp);
    }

    top--;
    printf("Last operation undone successfully!\n");
}

/* Display task counts. */
void displayStatistics(void)
{
    struct Task *temp = head;
    int total = 0, completed = 0, pending;

    while (temp != NULL)
    {
        total++;

        if (temp->completed == 1)
            completed++;

        temp = temp->next;
    }

    pending = total - completed;

    printf("\n--- TASK STATISTICS ---\n");
    printf("Total tasks: %d\n", total);
    printf("Completed tasks: %d\n", completed);
    printf("Pending tasks: %d\n", pending);
}

/* Release all dynamically allocated task nodes. */
void freeAllTasks(void)
{
    struct Task *temp;

    while (head != NULL)
    {
        temp = head;
        head = head->next;
        free(temp);
    }

    queueSize = 0;
}

int main(void)
{
    int choice;

    do
    {
        printf("\n===== SMART TO-DO LIST MANAGER =====\n");
        printf("1. Add Task\n");
        printf("2. Display Tasks\n");
        printf("3. Mark Task as Completed\n");
        printf("4. Delete Task\n");
        printf("5. Undo Last Operation\n");
        printf("6. Display Statistics\n");
        printf("7. Exit\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1:
                addTask();
                break;
            case 2:
                displayTasks();
                break;
            case 3:
                completeTask();
                break;
            case 4:
                deleteTask();
                break;
            case 5:
                undoOperation();
                break;
            case 6:
                displayStatistics();
                break;
            case 7:
                freeAllTasks();
                printf("Thank you for using Smart To-Do List Manager!\n");
                break;
            default:
                printf("Invalid choice! Try again.\n");
        }
    }
    while (choice != 7);

    return 0;
}
