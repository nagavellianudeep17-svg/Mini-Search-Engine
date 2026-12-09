
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define TABLE_SIZE 1009
#define MAX_FILES 50
#define MAX_WORD 100
#define MAX_QUERY 500
#define MAX_LINE 2048

// Word index node
typedef struct Node {
    char word[MAX_WORD];
    int count[MAX_FILES];
    struct Node *next;
} Node;

// File information
char filenames[MAX_FILES][256];
int fileCount = 0;

Node *hashTable[TABLE_SIZE];

// Common words to ignore
const char *stopWords[] = {
    "the", "is", "and", "a", "an", "of", "in",
    "to", "for", "on", "with", "are", "was",
    "were", "be", "this", "that", "it", "as",
    "at", "by", "or", "from", "has", "have",
    "had", "but", "not", "you", "your"
};

int stopCount = sizeof(stopWords) / sizeof(stopWords[0]);

// Check common words
int isStopWord(char *word) {
    for (int i = 0; i < stopCount; i++) {
        if (strcmp(word, stopWords[i]) == 0)
            return 1;
    }
    return 0;
}

// Hash function
unsigned int hashFunction(char *word) {
    unsigned int hash = 5381;

    while (*word)
        hash = ((hash << 5) + hash) + *word++;

    return hash % TABLE_SIZE;
}

// Find or create word node
Node *getNode(char *word) {
    unsigned int index = hashFunction(word);
    Node *current = hashTable[index];

    while (current != NULL) {
        if (strcmp(current->word, word) == 0)
            return current;

        current = current->next;
    }

    Node *newNode = calloc(1, sizeof(Node));

    if (newNode == NULL) {
        printf("Memory allocation failed!\n");
        exit(1);
    }

    strcpy(newNode->word, word);
    newNode->next = hashTable[index];
    hashTable[index] = newNode;

    return newNode;
}

// Add word to index
void addWord(char *word, int fileID) {
    if (strlen(word) == 0 || isStopWord(word))
        return;

    Node *node = getNode(word);
    node->count[fileID]++;
}

// Build index from a file
void indexFile(int fileID) {
    FILE *fp = fopen(filenames[fileID], "r");

    if (fp == NULL) {
        printf("Cannot open file: %s\n", filenames[fileID]);
        return;
    }

    char word[MAX_WORD];
    int ch, i = 0;

    while ((ch = fgetc(fp)) != EOF) {
        if (isalnum((unsigned char)ch)) {
            if (i < MAX_WORD - 1)
                word[i++] = (char)tolower((unsigned char)ch);
        } else {
            if (i > 0) {
                word[i] = '\0';
                addWord(word, fileID);
                i = 0;
            }
        }
    }

    if (i > 0) {
        word[i] = '\0';
        addWord(word, fileID);
    }

    fclose(fp);

    printf("Indexed: %s\n", filenames[fileID]);
}

// Find a word
Node *findWord(char *word) {
    unsigned int index = hashFunction(word);
    Node *current = hashTable[index];

    while (current != NULL) {
        if (strcmp(current->word, word) == 0)
            return current;

        current = current->next;
    }

    return NULL;
}

// Display snippet around matching word
void showSnippet(char *filename, char *target) {
    FILE *fp = fopen(filename, "r");

    if (fp == NULL)
        return;

    char line[MAX_LINE];

    while (fgets(line, sizeof(line), fp)) {
        char copy[MAX_LINE];
        strcpy(copy, line);

        for (int i = 0; copy[i]; i++)
            copy[i] = (char)tolower((unsigned char)copy[i]);

        if (strstr(copy, target) != NULL) {
            printf("    Snippet: %.150s\n", line);
            break;
        }
    }

    fclose(fp);
}

// Search and rank files
void search(char *query) {
    int scores[MAX_FILES] = {0};
    char words[50][MAX_WORD];
    int wordCount = 0;

    char *token = strtok(query, " \t\n");

    while (token != NULL && wordCount < 50) {
        int j = 0;

        for (int i = 0; token[i] && j < MAX_WORD - 1; i++) {
            if (isalnum((unsigned char)token[i]))
                words[wordCount][j++] =
                    (char)tolower((unsigned char)token[i]);
        }

        words[wordCount][j] = '\0';

        if (j > 0 && !isStopWord(words[wordCount]))
            wordCount++;

        token = strtok(NULL, " \t\n");
    }

    if (wordCount == 0) {
        printf("No searchable words found!\n");
        return;
    }

    for (int i = 0; i < wordCount; i++) {
        Node *node = findWord(words[i]);

        if (node != NULL) {
            for (int j = 0; j < fileCount; j++)
                scores[j] += node->count[j];
        }
    }

    // Display results in ranked order
    int displayed[MAX_FILES] = {0};
    int found = 0;

    printf("\n========== SEARCH RESULTS ==========\n");

    for (int k = 0; k < fileCount; k++) {
        int best = -1;

        for (int j = 0; j < fileCount; j++) {
            if (!displayed[j] && scores[j] > 0) {
                if (best == -1 || scores[j] > scores[best])
                    best = j;
            }
        }

        if (best == -1)
            break;

        displayed[best] = 1;
        found++;

        printf("\n%d. %s\n", found, filenames[best]);
        printf("   Match Score: %d\n", scores[best]);

        for (int i = 0; i < wordCount; i++) {
            Node *node = findWord(words[i]);

            if (node != NULL && node->count[best] > 0) {
                printf("   %s: %d times\n",
                       words[i], node->count[best]);

                showSnippet(filenames[best], words[i]);
            }
        }
    }

    if (found == 0)
        printf("No matching files found!\n");

    printf("\n====================================\n");
}

// Save index to a file
void saveIndex() {
    FILE *fp = fopen("index.txt", "w");

    if (fp == NULL) {
        printf("Cannot save index!\n");
        return;
    }

    for (int i = 0; i < TABLE_SIZE; i++) {
        Node *current = hashTable[i];

        while (current != NULL) {
            fprintf(fp, "%s:", current->word);

            for (int j = 0; j < fileCount; j++)
                fprintf(fp, " %s=%d",
                        filenames[j], current->count[j]);

            fprintf(fp, "\n");
            current = current->next;
        }
    }

    fclose(fp);
    printf("Index successfully saved to index.txt\n");
}

// Free allocated memory
void freeIndex() {
    for (int i = 0; i < TABLE_SIZE; i++) {
        Node *current = hashTable[i];

        while (current != NULL) {
            Node *temp = current;
            current = current->next;
            free(temp);
        }

        hashTable[i] = NULL;
    }
}

// Main function
int main() {
    int choice;

    printf("====================================\n");
    printf("        MINI SEARCH ENGINE\n");
    printf("====================================\n");

    printf("Enter number of text files (1-%d): ", MAX_FILES);
    scanf("%d", &fileCount);

    if (fileCount < 1 || fileCount > MAX_FILES) {
        printf("Invalid number of files!\n");
        return 1;
    }

    for (int i = 0; i < fileCount; i++) {
        printf("Enter file %d name: ", i + 1);
        scanf("%255s", filenames[i]);
    }

    printf("\nBuilding search index...\n");

    for (int i = 0; i < fileCount; i++)
        indexFile(i);

    do {
        printf("\n========== MINI SEARCH ENGINE ==========\n");
        printf("1. Search a word or multiple words\n");
        printf("2. Save search index\n");
        printf("3. Exit\n");
        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input!\n");
            break;
        }

        getchar();

        switch (choice) {
            case 1: {
                char query[MAX_QUERY];

                printf("Enter search query: ");
                if (fgets(query, sizeof(query), stdin) != NULL)
                    search(query);

                break;
            }

            case 2:
                saveIndex();
                break;

            case 3:
                printf("Thank you for using Mini Search Engine!\n");
                break;

            default:
                printf("Invalid choice! Try again.\n");
        }

    } while (choice != 3);

    freeIndex();

    return 0;
}
