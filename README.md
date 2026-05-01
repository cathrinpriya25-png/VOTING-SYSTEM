# Secure Named Pipe Based Distributed Voting and Result Aggregation System

## 1. Aim
To simulate a secure, distributed voting system utilizing Inter-Process Communication (IPC) techniques, specifically Named Pipes (FIFOs), in a Linux environment.

## 2. Problem Statement
In distributed architectures, independent processes frequently need to communicate structured data safely. The challenge is to construct a server (Aggregator) that can accept asynchronous requests from multiple clients (Voters) via a Named Pipe. The system must prevent duplicate data entry (one vote per voter ID), handle unexpected or invalid inputs safely, and present live analytical tracking without data race corruption across a robust UNIX pipeline.

## 3. Why this Project is Useful
- **Demonstrates IPC Mastery**: Highlights the ability to construct decoupled client-server applications using foundational system programming concepts.
- **Data Integrity**: Simulates real-world data validation (handling duplicates and bad parameters) before writing it to a datastore.
- **Practical Application**: Employs structural serialization over pipes instead of raw string parsing, which is essential in professional software engineering.

## 4. System Architecture
- **Aggregator Server**: Runs as a daemon-like process waiting on `/tmp/voting_fifo`. It maintains the central state (vote tally, voter history).
- **Voter Clients**: Ephemeral processes that spin up, prompt for input, open the FIFO, send a structured payload, and terminate.
- **Communication Channel**: A uni-directional named pipe (FIFO) managed by the OS kernel, enabling structured data (`VoteMessage`) transfer between unrelated processes.

## 5. IPC Concept Explanation & Named Pipe Working
Inter-Process Communication (IPC) allows isolated processes to exchange data securely. A **Named Pipe (FIFO)** is a special file within the Linux filesystem that acts as a conduit. 
Unlike standard pipes (`|`) which only work between related processes (parent/child via `fork()`), Named Pipes exist on the filesystem allowing completely independent, non-related processes (like our aggregator and voter instances) to communicate.
- The Aggregator creates the FIFO using `mkfifo()` and waits to read from it.
- Voters open the existing FIFO file path to write data.
- The kernel manages synchronization; if the pipe is full, writers block; if empty, readers block.

## 6. Modules & File Structure
- `common.h`: Defines shared macros (`FIFO_NAME`, limits) and the `VoteMessage` struct payload.
- `aggregator.c`: The persistent server. Handles creating the FIFO, tallying, state validation, and clean teardown.
- `voter.c`: The transient client. Takes user input, formats it securely into the `VoteMessage` struct, and pushes it.
- `Makefile`: Automates the GNU GCC build process.

## 7. Algorithm
### Aggregator
1. Create FIFO `/tmp/voting_fifo`.
2. Open FIFO in `O_RDONLY`.
3. Loop continuously: Read `VoteMessage` payload.
4. If `voter_id == -1`, break the loop.
5. Check if `voter_id` is in the `voter_ids` array. If yes, reject as duplicate.
6. Check if `candidate_choice` is valid. If no, reject as invalid.
7. Tally the vote and display live UI update.
8. On loop exit, calculate the winner and handle ties.
9. Delete the FIFO using `unlink()`.

### Voter
1. Prompt for `Voter ID` or `END`.
2. If `END`, format struct with `voter_id = -1`.
3. Otherwise, prompt for `candidate_choice` and format struct.
4. Open `/tmp/voting_fifo` in `O_WRONLY`.
5. Write struct to FIFO and exit securely.

## 8. Compilation Steps
*Note: This project relies heavily on POSIX system calls. You must execute this in a Linux environment (e.g., WSL, Ubuntu VM).*

Open your terminal in the project directory and run:
```bash
make
```

## 9. Execution Steps
You need at least two terminal windows open.

**Terminal 1 (Start the Aggregator):**
```bash
./aggregator
```

**Terminal 2 (Start casting votes):**
```bash
./voter
```
*(You can run `./voter` as many times as you want to simulate different voters).*

**To safely stop the system:**
Run `./voter` and type `END` when asked for the Voter ID.

## 10. Sample Input/Output
**Terminal 1 (Aggregator View):**
```
==============================
 Distributed Voting Aggregator
==============================
FIFO created successfully.
Waiting for votes...

Received vote from Voter ID: 101
Candidate: Alice
Status: Valid vote counted

Current Results:
Alice   : 1
Bob     : 0
Charlie : 0

Admin END command received. Stopping aggregator...

Final Result:
Total Valid Votes   : 1
Invalid Votes       : 0
Duplicate Votes     : 0
Winner              : Alice

FIFO deleted successfully. Aggregator exiting.
```

## 11. Viva Questions and Answers

**Q1: Why did you use a Named Pipe (FIFO) instead of an Ordinary Pipe?**
*Answer*: Ordinary pipes can only be used between related processes (e.g., a parent and a child created via `fork()`). Named Pipes exist as actual files on the filesystem, allowing completely separate, unrelated processes (our independently run Aggregator and Voters) to communicate.

**Q2: How does the aggregator know when all votes are done?**
*Answer*: The Aggregator runs in an infinite loop waiting for connections. We implemented an `END` protocol where the admin can send a specific payload (`voter_id = -1`), which the Aggregator intercepts to gracefully exit the loop and calculate the final results.

**Q3: What happens if two voters try to vote at the exact same microsecond?**
*Answer*: The Linux kernel handles concurrency on the Named Pipe. A single `write()` call of less than `PIPE_BUF` size (typically 4KB) is guaranteed to be atomic by the kernel. Because our `VoteMessage` struct is very small, kernel-level atomic writes prevent data corruption without needing explicit semaphores.

**Q4: How did you handle duplicate voting?**
*Answer*: The Aggregator maintains an array of `voter_id`s that have already voted. Upon receiving a struct payload, it iterates through this historical list. If the ID exists, the vote is immediately categorized as a duplicate and discarded from the main tally.

## 12. Future Enhancements
- **Shared Memory Implementation**: Upgrade the system to use Shared Memory (`shmget`, `shmat`) coupled with Semaphores for potentially faster state tracking.
- **Socket Networking**: Convert the Named Pipes to TCP/IP Sockets to allow voters from entirely different machines on a network to cast votes, rather than just locally on the same filesystem.
- **File Persistence**: Log the transactions directly to an encrypted text/CSV file so if the server crashes, state can be recovered on reboot.
