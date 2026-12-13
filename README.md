# number_lists

Program in C where several threads generate random `int` numbers at the same time and add them to two shared lists: one for negative numbers and one for positive numbers. At the end both lists are printed in ascending order, with the position of each number.

Tested on Linux (Ubuntu in a Docker container, with gcc and valgrind).

## Build

```
make
```

This compiles every `.c` from `src/` into an object file in `obj/` and then links them into the `number_lists` executable. If a header from `include/` changes, all the objects are compiled again.

Other rules of the Makefile:

| Rule | What it does |
|---|---|
| `make clean` | Deletes the `obj/` folder with the `.o` files. The executable stays. |
| `make fclean` | Does `make clean` and also deletes the `number_lists` executable. |
| `make re` | Does `make fclean` and then `make`, so everything is compiled again from zero. |

## Usage

```
./number_lists [threads] [numbers_per_thread]
```

- `threads`: total number of threads.
- `numbers_per_thread`: how many random numbers each thread generates.

```
$ ./number_lists 2 3
Negative numbers:
[0] -1977234015
[1] -1122777579
[2] -386645797
[3] -6642854
Positive numbers:
[0] 523749867
[1] 1686278130
```

The lists are printed in stdout. Errors are printed in stderr with the correct usage, and the program exits with 1:

```
$ ./number_lists abc 5
Error: The input is not a number.
Correct use is: ./number_lists [threads] [numbers_per_thread]
```

## How it works

- `parsing.c`: checks the arguments with `strtol`. They must be numbers bigger than 0 and not bigger than INT_MAX.
- `main.c`: allocates both lists, creates the mutex, starts the threads, sorts and prints the lists and frees everything.
- `threads.c`: creates all the threads first and then joins them, so they run in parallel. Each thread generates its numbers and adds them to the right list.
- `list.c`: adds a number to a list (protected with a mutex), sorts with `qsort` and prints.
- `data.c`: `error_exit` and `clean`.

## Development process

I built the program in small steps and tested each one before the commit. These are the steps and the problems I found on the way.

1. **Project structure and Makefile.** First a `main.c` that only printed something, to check the Makefile.
2. **Arguments.** First version with `atoi`, checking that there are 2 arguments and that they are bigger than 0.
3. **Lists without threads.** A struct for each list, both allocated at the start with space for all the numbers, filled with `rand()` in a loop in `main`.
   - Valgrind showed 80 bytes definitely lost: I was not freeing the lists. Fixed in the next commit.
   - The negative list was always empty, because `rand()` only gives numbers from 0 to RAND_MAX.
4. **Negative numbers.** Another `rand()` decides the sign. First I used `-nbr`, but then the smallest possible number is `-INT_MAX`, not `INT_MIN`, so I changed it to `-nbr - 1`.
5. **Threads.** The number generation moved to a thread routine. In the first version `pthread_join` was in the same loop as `pthread_create`, so each thread waited for the previous one. Helgrind showed 0 errors and the total was right, but only because the threads were not running at the same time.
6. **Threads in parallel.** I created all the threads first and joined them after. Now the total was wrong (some numbers were lost) and helgrind showed data races, because two threads could write in the same list at the same time.
7. **Mutex.** I added a mutex to each list. At first valgrind showed more than 24000 errors ("uninitialised value" inside `pthread_mutex_lock`): I had forgotten `pthread_mutex_init`. After adding it the total was right and helgrind showed 0 errors.
8. **Sorting.** I first wrote a bubble sort. It worked with few numbers but it was too slow with many numbers, so I changed it to `qsort`.
9. **Arguments with strtol.** `./number_lists 5 10abc` was accepted as 10, and `./number_lists abc 5` said "Values must be bigger than 0" instead of saying it is not a number. I changed `atoi` to `strtol`, checking the whole argument and the limits. I also saw that the errors were printed in stdout (they were still shown with `2>/dev/null`), so I moved them to stderr.
10. **Errors.** `./number_lists 2147483647 2147483647` gave a segmentation fault, because the `malloc` of the lists failed and nothing checked it. I added checks for `malloc`, `pthread_mutex_init` and `pthread_create`, and a `clean` function to free everything before exiting with an error. While doing this I had two bugs: `data.` instead of `data->` in `clean` (compile error), and a missing `!` in the malloc check that made the program always say "Malloc failed".
11. **Limit of numbers.** With those values valgrind still showed 2 errors: `Argument 'size' of function malloc has a fishy (possibly negative) value`. The size asked was almost 2^64 bytes. It was not a leak, but I added a limit: `threads * numbers_per_thread` can't be bigger than INT_MAX, so the program stops before asking for an impossible amount of memory.
12. **Zero.** Reading the exercise again, 0 is not positive or negative, but it was added to the positive list. Now a thread that gets a 0 generates another number.

## Tests

There are no unit tests. I tested the program by hand during the development (some commands more than once, after each change):

| Command | What I checked |
|---|---|
| `./number_lists`, `./number_lists abc 5`, `./number_lists 5 10abc` | Wrong arguments: error and usage |
| `./number_lists 2>/dev/null` | Errors go to stderr, so nothing should be shown |
| `./number_lists 2 2`, `./number_lists 2 5`, `./number_lists 2 3` | Small runs to see the lists, the signs and the order |
| `./number_lists 8 100000 \| grep -c "^\["` | The total must be 8 × 100000 = 800000 |
| `valgrind --leak-check=full ./number_lists 2 5 > /dev/null` | Memory leaks |
| `valgrind --leak-check=full ./number_lists 4 1000 > /dev/null` | Leaks and errors with threads |
| `valgrind --tool=helgrind ./number_lists 4 1000 > /dev/null` | Data races between threads |
| `time ./number_lists 8 100000 > /dev/null` | Speed after changing to `qsort` |
| `./number_lists 2147483647 2147483647`, also with `valgrind` | The biggest values |

Final state: no warnings with `-Wall -Wextra -Werror`, no leaks and no errors in valgrind and helgrind.

## Decisions

- **0 is not added to any list.** It is not positive or negative, so when a thread gets a 0 it generates another number. This way every thread adds exactly `numbers_per_thread` numbers.
- **Range from INT_MIN to INT_MAX.** `rand()` only gives numbers from 0 to RAND_MAX (INT_MAX in Linux). Another `rand()` decides the sign, and negative numbers are `-nbr - 1` so INT_MIN can also come out.
- **One mutex for each list.** A thread adding a negative number doesn't block a thread adding a positive one.
- **Lists allocated at the start.** Each list has space for all the numbers (`threads * numbers_per_thread`) because we don't know how many will be negative. It uses more memory, but there is no realloc while the threads are running.
- **Limit of numbers.** `threads * numbers_per_thread` can't be bigger than INT_MAX. This limits how many numbers are generated, not their values.
- **compare uses `a - b`.** With numbers of different sign this could overflow, but each list only has numbers of one sign, so here it can't happen.

## Time

The test asked for about 2 hours. It took me about 2 h 20 min, a bit more than planned.

## Version made with AI (`V2/` folder)

In the in-person interview I was asked to make a version of the exercise with AI. It is in the `V2/` folder.

Any AI can write a "better" version of a program. What I wanted to show is how I check what it gives me: I compared it with my version, measured it, tried to break it and **decided by myself which changes to keep and which to reject**. I made those decisions thinking about the kind of software the company makes (mission-critical communications), where reliability and predictable behaviour are very important.

### How it was done

1. I gave the AI the exercise and my code and asked for an analysis: what works, what is slow and what is fragile.
2. Its first answer was a completely new program. **I didn't use it**, because it didn't show how my own code could be improved. I asked it to start from an exact copy of my code, keeping my files, functions and style, so every file can be compared with mine.
3. For every proposed change I looked at the reason, the tests and the measurements, and decided whether to keep it.

The analysis found **no bugs in the result** of my version: right lists, no leaks, no data races. The problems were speed and robustness.

### My decisions

| AI proposal | My decision | Why |
|---|---|---|
| Make all threads wait until the last one is created and then start together | **Rejected: I kept my way** (each thread starts when it is created) | It guaranteed that all threads work at the same time, but it needs all of them alive at once: with 50,000 threads it failed (`Resource temporarily unavailable`), while my way works with 100,000. The cost of my way is that, with few numbers, the first threads can finish before the last ones start. I prefer the version that doesn't fail with more threads. |
| One random generator per thread (SplitMix64) instead of `rand()` | **Kept** | `rand()` has a hidden lock shared by all threads, so with 16 threads they spent most of the time waiting: 9.1 s, slower than with 1 thread. It also covers the whole `int` range without depending on `RAND_MAX`, and the seed comes from the operating system, so two runs in the same second are different. It is not cryptographic, but the exercise only asks for random numbers. |
| Each thread keeps its numbers in two arrays of 4096 and adds them in groups | **Kept** | The mutex is taken once every 4096 numbers instead of once per number, and only to reserve the positions. |
| Radix sort instead of `qsort` | **Kept** | Sorting 16 million numbers goes from about 1.9 s to less than 0.5 s. Cost: about 40 lines of own code. |
| Lines written in blocks of 64 KB instead of one `printf` per line | **Kept** | About 1 s less with 16 million lines. Cost: about 60 lines of own code. |
| Errors returned to `main` instead of `exit()` inside the modules | **Kept** | Everything is freed in one place. Also, with the output going to a full disk (`> /dev/full`) my version exits with 0 and the lists are lost without any message; V2 shows `Error: writing the lists: No space left on device` and exits with 1. |
| Stricter arguments | **Kept** | `" 4"` and `+4` are rejected, and the message says which argument is wrong. |

The radix sort and the blocks are the only changes that are just about speed. Even if reliability is more important here, I kept them because their tests compare them with `qsort` and `printf`, so I know they give the same result. The output format is the same as in my version.

### Performance

Best of 3 runs, output to `/dev/null`, Docker container with 8 cores:

| Arguments | My version | V2 |
|---|---|---|
| `1 16000000` | 3.88 s | 0.57 s |
| `16 1000000` | 9.08 s | 0.47 s |
| `64 250000` | 9.14 s | 0.47 s |
| `100000 1` | 3.58 s | 3.26 s |

### How the changes were checked

```
cd V2
make test     # 129 unit checks and 25 integration tests
make check    # the same, plus Valgrind, Helgrind, AddressSanitizer and ThreadSanitizer
```

- **Unit tests** (`V2/tests/unit/`): arguments, the random generator (including a seed that gives exactly 0), the list with 8 threads adding at the same time, the radix sort against `qsort`, the output against `printf`, and full runs of `start_threads`.
- **Integration tests** (`V2/tests/integration.sh`): 16 kinds of wrong arguments, 7 valid runs where every printed line is checked (position, sign, order and total), two runs giving different numbers, and a write error with `/dev/full`.
- **Do the tests catch bugs?** 18 bugs were added on purpose, one at a time, to a copy of the code (no mutex, 0 not drawn again, errors on stdout, a list not sorted, a lost group of numbers, wrong output format...). The tests failed for all 18.
- **Mistakes of the AI found while checking:** AddressSanitizer found a bug in one of the tests the AI had written, and comparing V2 with my version showed the problem with many threads described above.

## About this README

I used AI to help me write this README. What it explains comes from my own work on the exercise: the decisions I took, the problems I found while developing and the tests I ran. I used the AI to give it a clear format and to put my notes in order.

All the tests in the Tests section were done by me, by hand, in the Docker container while I was writing the code. I didn't remember every command I had run, so I saved my shell history with `history -w` and gave it to the AI to get the list of tests from it, instead of writing them all again by hand.
