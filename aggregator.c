#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdbool.h>
#include "common.h"

int main() {
    int fd;
    VoteMessage vote;
    
    // State variables
    int voter_ids[MAX_VOTERS];
    int voter_count = 0;
    
    // 0: Alice, 1: Bob, 2: Charlie
    int candidate_votes[NUM_CANDIDATES] = {0}; 
    int valid_votes = 0;
    int invalid_votes = 0;
    int duplicate_votes = 0;
    
    // Create the FIFO (named pipe) if it doesn't exist
    if (mkfifo(FIFO_NAME, 0666) == -1) {
        // If it already exists, mkfifo returns -1. We can safely ignore it or log it.
        // The file might be lingering from a previous failed run.
    }
    
    printf("==============================\n");
    printf(" Distributed Voting Aggregator\n");
    printf("==============================\n");
    printf("FIFO created successfully.\n");
    printf("Waiting for votes...\n\n");
    
    // Open FIFO for reading. 
    // This call blocks until a client opens it for writing.
    fd = open(FIFO_NAME, O_RDONLY);
    if (fd == -1) {
        perror("Error opening FIFO");
        exit(EXIT_FAILURE);
    }
    
    while (1) {
        // Read data from the FIFO
        ssize_t bytes_read = read(fd, &vote, sizeof(VoteMessage));
        
        if (bytes_read == sizeof(VoteMessage)) {
            // Check for Admin END command
            if (vote.voter_id == -1) {
                printf("Admin END command received. Stopping aggregator...\n\n");
                break;
            }
            
            printf("Received vote from Voter ID: %d\n", vote.voter_id);
            
            // Duplicate voter validation
            bool is_duplicate = false;
            for (int i = 0; i < voter_count; i++) {
                if (voter_ids[i] == vote.voter_id) {
                    is_duplicate = true;
                    break;
                }
            }
            
            if (is_duplicate) {
                printf("Status: Duplicate vote. Rejected.\n\n");
                duplicate_votes++;
                continue;
            }
            
            // Record the voter ID to prevent future duplicates
            if (voter_count < MAX_VOTERS) {
                voter_ids[voter_count++] = vote.voter_id;
            } else {
                printf("Error: Maximum voter limit reached. Cannot accept more voters.\n");
                continue;
            }
            
            // Candidate vote validation and tallying
            if (vote.candidate_choice >= 1 && vote.candidate_choice <= NUM_CANDIDATES) {
                switch(vote.candidate_choice) {
                    case 1: printf("Candidate: Alice\n"); break;
                    case 2: printf("Candidate: Bob\n"); break;
                    case 3: printf("Candidate: Charlie\n"); break;
                }
                printf("Status: Valid vote counted\n\n");
                
                // Array is 0-indexed, choices are 1-indexed
                candidate_votes[vote.candidate_choice - 1]++;
                valid_votes++;
            } else {
                printf("Candidate: Unknown (%d)\n", vote.candidate_choice);
                printf("Status: Invalid vote. Rejected.\n\n");
                invalid_votes++;
            }
            
            // Display Current Live Results
            printf("Current Results:\n");
            printf("Alice   : %d\n", candidate_votes[0]);
            printf("Bob     : %d\n", candidate_votes[1]);
            printf("Charlie : %d\n\n", candidate_votes[2]);
            
        } else if (bytes_read == 0) {
            // EOF reached: All writers closed their ends.
            // Re-open to wait for new clients blocking until one arrives.
            close(fd);
            fd = open(FIFO_NAME, O_RDONLY);
            if (fd == -1) {
                perror("Error reopening FIFO");
                break;
            }
        } else {
            perror("Error reading from FIFO");
            break;
        }
    }
    
    close(fd);
    
    // Display Final Results Summary
    printf("Final Result:\n");
    printf("Total Valid Votes   : %d\n", valid_votes);
    printf("Invalid Votes       : %d\n", invalid_votes);
    printf("Duplicate Votes     : %d\n", duplicate_votes);
    
    // Calculate Winner
    int max_votes = -1;
    int winner_index = -1;
    bool is_tie = false;
    
    for (int i = 0; i < NUM_CANDIDATES; i++) {
        if (candidate_votes[i] > max_votes) {
            max_votes = candidate_votes[i];
            winner_index = i;
            is_tie = false;
        } else if (candidate_votes[i] == max_votes) {
            is_tie = true;
        }
    }
    
    if (valid_votes == 0) {
        printf("Winner              : None (No valid votes)\n");
    } else if (is_tie) {
        printf("Winner              : TIE\n");
    } else {
        const char *winner_name = "";
        if (winner_index == 0) winner_name = "Alice";
        else if (winner_index == 1) winner_name = "Bob";
        else if (winner_index == 2) winner_name = "Charlie";
        
        printf("Winner              : %s\n", winner_name);
    }
    
    // Clean up FIFO explicitly
    if (unlink(FIFO_NAME) == 0) {
        printf("\nFIFO deleted successfully. Aggregator exiting.\n");
    } else {
        perror("\nError deleting FIFO");
    }
    
    return 0;
}
