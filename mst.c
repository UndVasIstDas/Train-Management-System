#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>
#include <ctype.h>

// Strucs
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

// Train queues (stations)
Train* westbound_high = NULL;
Train* westbound_low = NULL;
Train* eastbound_high = NULL;
Train* eastbound_low = NULL;

int train_count = 0;
int trains_waiting = 0;
int crossing_train_id = -1;

char last_direction = 'E'; // Start with eastbound to allow westbound first
int same_direction_count = 0;

struct timespec start_time, current_time;

FILE* output_file = NULL;

// Mutexes
pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t track_mutex = PTHREAD_MUTEX_INITIALIZER;

// Condition Variables
pthread_cond_t load_trains_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t add_train_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t train_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t track_empty_cond = PTHREAD_COND_INITIALIZER;

void time_passed(char* buffer) {
    clock_gettime(CLOCK_MONOTONIC, &current_time);
    long nanoseconds = current_time.tv_nsec - start_time.tv_nsec;
    long seconds = current_time.tv_sec - start_time.tv_sec;

    // Ensure nanoseconds is non-negative
    if (nanoseconds < 0) {
        seconds--;
        nanoseconds += 1000000000;
    } // if

    // Cascade time conversion
    long tenths = nanoseconds / 100000000;
    int minutes = seconds / 60;
    seconds = seconds % 60;
    int hours = minutes / 60;
    minutes = minutes % 60;

    snprintf(buffer, sizeof(char) * 11, "%02d:%02d:%02ld.%01ld", hours, minutes, seconds, tenths);
} // time_passed

void enqueue_train(Train* new_train, char type) {
    // Select appropriate station queue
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

    // Insert at end of queue
    if (*station == NULL) {
        *station = new_train;
        return;
    } // if
    
    Train* current = *station;
    Train* previous = NULL;

    // Insert in order based on loading time then train ID
    while (current != NULL) {
        int new_loading = new_train->train_info->loading_time;
        int current_loading = current->train_info->loading_time;
        int new_id = new_train->train_info->id;
        int current_id = current->train_info->id;

        if (new_loading < current_loading) {
            break;
        } // if

        if (new_loading == current_loading && new_id < current_id) {
            break;
        } // if

        previous = current;
        current = current->next;
    } // while

    new_train->next = current;
    if (previous == NULL) {
        *station = new_train;
    } else {
        previous->next = new_train;
    } // else
    
} // add_train

void dequeue_train(Train* removed, char type) {
    // Select appropriate station queue
    Train** station = NULL;
    TrainInfo* removed_info = removed->train_info;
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
        return;
    } // if

    // Train is the head of the queue
    if ((*station)->train_info->id == removed_info->id) {
        Train* temp = *station;
        *station = (*station)->next;
        free(temp);
        return;
    } // if

    // Find train and remove it
    Train* current = *station;
    while (current->next != NULL && current->next->train_info->id != removed_info->id) {
        current = current->next;
    } // while

    if (current->next != NULL) {
        Train* temp = current->next;
        current->next = current->next->next;
        free(temp);
    } // if
} // dequeue_train

Train* select_between_trains(Train* east, Train* west) {
    if (east != NULL && west != NULL) {
        if (last_direction == 'E') {
            return west;
        } else {
            return east;
        } // else
    } else if (east != NULL) {
        return east;
    } else {
        return west;
    } // else
} // select_between_trains

void update_direction(Train* chosen) {
    if (chosen == NULL) {
        return;
    } // if
    
    char chosen_direction = toupper(chosen->train_info->type);
    
    if (chosen_direction == last_direction) {
        same_direction_count++;
    } else {
        same_direction_count = 1;
    } // else

    last_direction = chosen_direction;
} // update_direction

Train* select_next_train() {
    Train* chosen = NULL;

    // Check what trains exist
    int east_high_exists = (eastbound_high != NULL);
    int west_high_exists = (westbound_high != NULL);
    int east_low_exists = (eastbound_low != NULL);
    int west_low_exists = (westbound_low != NULL);

    // Anti-starvation rule
    if (same_direction_count >= 2) {
        if (last_direction == 'E' && (west_high_exists || west_low_exists)) {
            // Last was eastbound, prioritize westbound
            chosen = west_high_exists ? westbound_high : westbound_low;
            same_direction_count = 1;
            last_direction = 'W';
            return chosen;
        } else if (last_direction == 'W' && (east_high_exists || east_low_exists)) {
            // Last was westbound, prioritize eastbound
            chosen = east_high_exists ? eastbound_high : eastbound_low;
            same_direction_count = 1;
            last_direction = 'E';
            return chosen;
        } // else if
    } // if

    // Select based on priority, then direction rules
    if (east_high_exists || west_high_exists) {
        chosen = select_between_trains(eastbound_high, westbound_high);
    } else if (east_low_exists || west_low_exists) {
        chosen = select_between_trains(eastbound_low, westbound_low);
    } // else if

    // Update tracking
    update_direction(chosen);
    
    return chosen;
} // select_next_train

void* train_thread(void* train_info_void) {
    // Unpack train info
    TrainInfo* train_info = (TrainInfo*) train_info_void;
    char* direction = (train_info->type == 'W' || train_info->type == 'w') ? "West" : "East";
    int id = train_info->id;
    int loading_time = train_info->loading_time;
    int crossing_time = train_info->crossing_time;
    char type = train_info->type;
    
    char time[11]; // hh:mm:ss.s

    // Wait for signal to start loading then simulate loading
    pthread_mutex_lock(&queue_mutex);
    while (start_time.tv_sec == -1) {
        pthread_cond_wait(&load_trains_cond, &queue_mutex);
    } // while
    pthread_mutex_unlock(&queue_mutex);

    usleep(loading_time * 100000);
    time_passed(time);
    fprintf(output_file, "%s Train %2d is ready to go %4s\n", time, id, direction);
    printf("%s Train %2d is ready to go %4s\n", time, id, direction);

    // Add train to appropriate station queue
    pthread_mutex_lock(&queue_mutex);
    Train* new_train = malloc(sizeof(Train));
    new_train->train_info = train_info;
    enqueue_train(new_train, type);
    trains_waiting++;
    pthread_cond_signal(&add_train_cond);
    pthread_mutex_unlock(&queue_mutex);

    // Wait to be selected to cross the track then cross
    pthread_mutex_lock(&track_mutex);
    while (crossing_train_id != id) {
        pthread_cond_wait(&train_cond, &track_mutex);
    } // while
    
    time_passed(time);
    fprintf(output_file, "%s Train %2d is ON the main track going %4s\n", time, id, direction);
    printf("%s Train %2d is ON the main track going %4s\n", time, id, direction);
    usleep(crossing_time * 100000);
    time_passed(time);
    fprintf(output_file, "%s Train %2d is OFF the main track after going %4s\n", time, id, direction);
    printf("%s Train %2d is OFF the main track after going %4s\n", time, id, direction);
    crossing_train_id = -1;
    pthread_cond_signal(&track_empty_cond);
    pthread_mutex_unlock(&track_mutex);

    return NULL;
} // train_thread

int main (int argc, char *argv[]) {
    if (argc != 2) {
        printf("Useage: ./mst <inputfile>\n");
        exit(1);
    } // if

    FILE* input_file = fopen(argv[1], "r");
    if (input_file == NULL) {
        printf("Could not open file %s", argv[1]);
        exit(1);
    } // if

    output_file = fopen("output.txt", "w");
    if (output_file == NULL) {
        printf("Could not open output file\n");
        exit(1);
    } // if

    // Set start time to invalid value so train threads have a condition to wait on
    start_time.tv_sec = -1;

    // Get train data from input file and create train threads
    char buf[10];
    while (fscanf(input_file, "%s", buf) == 1) {
        TrainInfo* new_train_info = malloc(sizeof(TrainInfo));
        new_train_info->id = train_count;
        new_train_info->type = buf[0];

        fscanf(input_file, "%s", buf);
        new_train_info->loading_time = atoi(buf);

        fscanf(input_file, "%s", buf);
        new_train_info->crossing_time = atoi(buf);

        pthread_create(&new_train_info->thread, NULL, train_thread, (void*)new_train_info);
        train_count++;
    } // while
    fclose(input_file);

    // Start timer
    if (clock_gettime(CLOCK_MONOTONIC, &start_time)) {
        printf("Error getting start time\n");
        exit(1);
    } // if

    pthread_cond_broadcast(&load_trains_cond);
    
    int trains_crossed = 0;
    while (trains_crossed < train_count) {
        // Select next train to cross
        Train* next_train = NULL;
        pthread_mutex_lock(&queue_mutex);
        while (trains_waiting == 0) {
            pthread_cond_wait(&add_train_cond, &queue_mutex);
        } // while

        next_train = select_next_train();
        if (next_train == NULL) {
            printf("Error: No train selected to cross\n");
            exit(1);
        } // if

        pthread_mutex_unlock(&queue_mutex);

        // Signal selected train to cross
        pthread_mutex_lock(&track_mutex);
        TrainInfo* train_info = next_train->train_info;
        crossing_train_id = train_info->id;
        pthread_cond_broadcast(&train_cond);
        
        // Wait for train to finish crossing
        while (crossing_train_id != -1) {
            pthread_cond_wait(&track_empty_cond, &track_mutex);
        } // while
        
        pthread_mutex_unlock(&track_mutex);
        
        // Remove train from queue and clean up
        pthread_mutex_lock(&queue_mutex);
        dequeue_train(next_train, train_info->type);
        trains_waiting--;
        trains_crossed++;
        pthread_mutex_unlock(&queue_mutex);

        pthread_join(train_info->thread, NULL);
        free(train_info);
    } // while

    pthread_mutex_destroy(&queue_mutex);
    pthread_mutex_destroy(&track_mutex);
    pthread_cond_destroy(&load_trains_cond);
    pthread_cond_destroy(&add_train_cond);  
    pthread_cond_destroy(&train_cond);
    pthread_cond_destroy(&track_empty_cond);

    fclose(output_file);
    return 0;
} // main