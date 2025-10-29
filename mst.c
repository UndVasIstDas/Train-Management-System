#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include<unistd.h>

typedef struct Threads Threads;
struct Threads {
    pthread_t thread;
    Threads* next;
};

typedef struct TrainInfo TrainInfo;
struct TrainInfo {
    int id;
    char type; // E/e is high/low eastbound, W/w is high/low westbound
    int loading_time;
    int crossing_time;
    pthread_t thread;
};

typedef struct Train Train;
struct Train {
    TrainInfo* train_info;
    Train* next;
};

// Stations
Train* westbound_high = NULL;
Train* westbound_low = NULL;
Train* eastbound_high = NULL;
Train* eastbound_low = NULL;

int train_count = 0;
int trains_waiting = 0;
int train_to_cross = -1;

int last_direction = 0; // 0 is eastbound, 1 is westbound
int same_direction_count = 0;

// Mutexes
pthread_mutex_t station_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t track_mutex = PTHREAD_MUTEX_INITIALIZER;

// Condition Variables
pthread_cond_t load_trains_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t add_train_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t train_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t track_empty_cond = PTHREAD_COND_INITIALIZER;

int crossing_train_id = 0;

void enqueue_train(Train* new_train, char type) {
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
        while ((*station)->next != NULL) {
            *station = (*station)->next;
        } // while
        (*station)->next = new_train;
    } // else
} // add_train

void print_train(TrainInfo* info) {
    printf("Train ID: %d, Type: %c, Loading Time: %d, Crossing Time: %d\n",
            info->id, info->type, info->loading_time, info->crossing_time);
} // print_train

void print_trains() {
    Train* stations[] = {eastbound_high, eastbound_low, westbound_high, westbound_low};
    for (int i = 0; i < 4; i++) {
        Train* current = stations[i];
        while (current != NULL) {
            TrainInfo* info = current->train_info;
            print_train(info);
            current = current->next;
        } // while
    } // for
} // print_trains

Train* select_next_train() {
     
    Train* chosen = NULL;

    // Check if there are high priority trains waiting to cross
    int high_exists = (eastbound_high != NULL || westbound_high != NULL);

    Train* east = NULL;
    Train* west = NULL;
    
    // Pick a train from each direction based on priority
    if (high_exists) {
        east = eastbound_high;
        west = westbound_high;
    } else {
        east = eastbound_low;
        west = westbound_low;
    } // else

    // Ensure one direction doesn't starve
    if (same_direction_count >= 2 && last_direction == 0 && west != NULL) {
        chosen = west;
    } else if (same_direction_count >= 2 && last_direction == 1 && east != NULL) {
        chosen = east;
    } // else if

    if (chosen != NULL) {
        return chosen;
    } // if
    return NULL;
} // select_next_train

TrainInfo* easy_next_train() {
    Train* stations[] = {eastbound_high, eastbound_low, westbound_high, westbound_low};
    for (int i = 0; i < 4; i++) {
        Train* station = stations[i];
        if (station != NULL) {
            stations[i] = station->next;
            return station->train_info;
        } // if
    } // for
    return NULL;
} // easy_next_train

void free_trains() {
    Train* stations[] = {westbound_high, westbound_low, eastbound_high, eastbound_low};
    for (int i = 0; i < 4; i++) {
        Train* current = stations[i];
        while (current != NULL) {
            Train* temp = current;
            current = current->next;
            free(temp->train_info);
            free(temp);
        } // while
    } // for
} // free_trains

void* train_thread(void* train_info_void) {
    TrainInfo* train_info = (TrainInfo*) train_info_void;

    printf("Entered train thread %d\n", train_info->id);
    pthread_cond_wait(&load_trains_cond, &station_mutex);
    pthread_mutex_unlock(&station_mutex);

    usleep(train_info->loading_time * 1000);
    printf("Train %d finished loading\n", train_info->id);

    // Add train to appropriate station queue
    pthread_mutex_lock(&station_mutex);
    Train* new_train = malloc(sizeof(Train));
    new_train->train_info = train_info;
    enqueue_train(new_train, train_info->type);
    printf("Train %d added to station queue %c\n", train_info->id, train_info->type);
    trains_waiting++;
    pthread_cond_signal(&add_train_cond);
    pthread_mutex_unlock(&station_mutex);

    // Wait to be selected to cross the track then cross
    pthread_mutex_lock(&track_mutex);
    while (train_to_cross != train_info->id) {
        pthread_cond_wait(&train_cond, &track_mutex);
    } // while
    printf("Train %d is crossing the track\n", train_info->id);
    usleep(train_info->crossing_time * 1000);
    printf("Train %d has crossed the track\n", train_info->id);
    train_to_cross = -1;
    pthread_mutex_unlock(&track_mutex);

    return NULL;
} // train_thread

int main (int argc, char *argv[]) {
    
    if (argc < 2) {
        printf("Useage: ./mst <inputfile>\n");
        exit(1);
    } // if

    FILE* ptr = fopen(argv[1], "r");
    if (ptr == NULL) {
        printf("Could not open file %s", argv[1]);
        exit(1);
    } // if

    char buf[100];
    while (fscanf(ptr, "%s", buf) == 1) {
        TrainInfo* new_train_info = malloc(sizeof(Train));
        new_train_info->id = train_count;
        new_train_info->type = buf[0];

        fscanf(ptr, "%s", buf);
        new_train_info->loading_time = atoi(buf);

        fscanf(ptr, "%s", buf);
        new_train_info->crossing_time = atoi(buf);

        pthread_create(&new_train_info->thread, NULL, train_thread, new_train_info);
        train_count++;
    } // while
    fclose(ptr);

    printf("All trains created. Total trains: %d\n", train_count);
    pthread_cond_broadcast(&load_trains_cond);
    
    int trains_crossed = 0;
    while (trains_crossed < train_count) {
        while (trains_waiting == 0) {
            pthread_mutex_lock(&station_mutex);
            pthread_cond_wait(&add_train_cond, &station_mutex);
            pthread_mutex_unlock(&station_mutex);
        } // while

        TrainInfo* next_train = easy_next_train();
        if (next_train == NULL) {
            printf("Error: No train selected to cross\n");
            exit(1);
        } // if
        
        pthread_join(next_train->thread, NULL);
        train_to_cross = next_train->id;
        pthread_cond_signal(&train_cond);
        trains_waiting--;
    } // while

    free_trains();
    return 0;
} // main