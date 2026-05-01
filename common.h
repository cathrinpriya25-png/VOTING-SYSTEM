#ifndef COMMON_H
#define COMMON_H

#define FIFO_NAME "/tmp/voting_fifo"
#define MAX_VOTERS 1000
#define NUM_CANDIDATES 3

// Structure to pass data between voter and aggregator
typedef struct {
    int voter_id;
    int candidate_choice;
} VoteMessage;

// Candidates:
// 1 = Alice
// 2 = Bob
// 3 = Charlie

// End Command: voter_id = -1

#endif
