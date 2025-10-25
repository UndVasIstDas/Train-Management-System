#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

typedef struct Train Train;
struct Train {
    int id;
    char type; // E/e is high/low eastbound, W/w is high/low westbound
    int loading_time;
    int crossing_time;
    Train* next;
};

// Stations
Train* westbound_high = NULL;
Train* westbound_low = NULL;
Train* eastbound_high = NULL;
Train* eastbound_low = NULL;

int train_count = 0;

// Mutexes
pthread_mutex_t station_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t track_mutex = PTHREAD_MUTEX_INITIALIZER;

// Condition Variables
pthread_cond_t load_trains_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t add_train_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t train_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t track_empty_cond = PTHREAD_COND_INITIALIZER;

int crossing_train_id = 0;

void add_train(Train* new_train, char type) {
    Train** station = NULL;
    if (type == 'E') {
        station = &eastbound_high;
    } else if (type == 'e') {
        station = &eastbound_low;
    } else if (type == 'W') {
        station = &westbound_high;
    } else {
        station = &westbound_low;
    } // else

    if (*station == NULL) {
            *station = new_train;
    } else {
        new_train->next = *station;
        *station = new_train;
    } // else
} // add_train

void print_trains() {
    Train* trains[] = {eastbound_high, eastbound_low, westbound_high, westbound_low};
    for (int i = 0; i < 4; i++) {
        Train* current = trains[i];
        while (current != NULL) {
            printf("Train ID: %d, Type: %c, Loading Time: %d, Crossing Time: %d\n",
                   current->id, current->type, current->loading_time, current->crossing_time);
            current = current->next;
        } // while
    } // for
} // print_trains

void free_trains() {
    Train* stations[] = {westbound_high, westbound_low, eastbound_high, eastbound_low};
    for (int i = 0; i < 4; i++) {
        Train* current = stations[i];
        while (current != NULL) {
            Train* temp = current;
            current = current->next;
            free(temp);
        } // while
    } // for
} // free_trains

int main (int argc, char *argv[]) {
    
    if (argc < 2) {
        printf("Useage: ./ssi <inputfile>\n");
        exit(1);
    } // if

    FILE* ptr = fopen(argv[1], "r");
    if (ptr == NULL) {
        printf("Could not open file %s", argv[1]);
        exit(1);
    } // if

    char buf[100];
    int id = 0;
    while (fscanf(ptr, "%s", buf) == 1) {
        Train* new_train = malloc(sizeof(Train));
        new_train->id = id++;
        new_train->type = buf[0];

        fscanf(ptr, "%s", buf);
        new_train->loading_time = atoi(buf);

        fscanf(ptr, "%s", buf);
        new_train->crossing_time = atoi(buf);
        
        add_train(new_train, new_train->type);
        train_count++;
    } // while
    print_trains();
    
    fclose(ptr);
    free_trains();
    return 0;
} // main