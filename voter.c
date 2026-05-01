#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "common.h"

int main() {
    int fd;
    VoteMessage vote;
    char input[100];
    
    printf("--- Voter Client ---\n");
    printf("Enter Voter ID (or type 'END' to stop aggregator): ");
    
    if (fgets(input, sizeof(input), stdin) == NULL) {
        return 1;
    }
    
    // Remove the trailing newline character from fgets
    input[strcspn(input, "\n")] = 0;
    
    // Check if the user entered the END command
    if (strcmp(input, "END") == 0) {
        vote.voter_id = -1;
        vote.candidate_choice = 0;
    } else {
        vote.voter_id = atoi(input);
        
        if (vote.voter_id <= 0) {
            printf("Invalid Voter ID. Must be a positive integer.\n");
            return 1;
        }
        
        printf("\nCandidates:\n");
        printf("1. Alice\n");
        printf("2. Bob\n");
        printf("3. Charlie\n");
        printf("Enter your choice (1-3): ");
        
        if (scanf("%d", &vote.candidate_choice) != 1) {
            printf("Invalid input for candidate choice.\n");
            return 1;
        }
    }
    
    // Open the FIFO for writing only
    // This will block until the aggregator is running and opens it for reading
    fd = open(FIFO_NAME, O_WRONLY);
    if (fd == -1) {
        perror("Error opening FIFO. Is the aggregator running?");
        exit(EXIT_FAILURE);
    }
    
    // Write the struct securely through the pipe
    if (write(fd, &vote, sizeof(VoteMessage)) == -1) {
        perror("Error writing to FIFO");
        close(fd);
        exit(EXIT_FAILURE);
    }
    
    // Notify the user
    if (vote.voter_id == -1) {
        printf("END command sent to aggregator.\n");
    } else {
        printf("Vote sent successfully to the aggregator.\n");
    }
    
    close(fd);
    return 0;
}
