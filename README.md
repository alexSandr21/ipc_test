DESCRIPTION
--------------------

The project is the test project for IPC solution.

REQUIREMENTS
--------------------

Producer:
- reads the payload size of the data packet from the
command line parameters;
- produces data packets of the specified length (for example, random bytes or
a sequence of numbers);
- supplements them with metadata: timestamp, sequence number, checksum;
- transfers them in the most efficient way to the second process;
- can stop and resume data transmission using signals or
by pressing any key.

Consumer:
- receives data packets from the first process;
- checks the checksum and other metadata;
- regularly (for example, once a second) displays information about the received packets:
total number, number per second, number of bytes per second;
- can stop and resume data reception using signals or
by pressing any key (the candidate must independently decide and describe what
happens to the data from the first process during the pause).


COMPILATION
--------------------

`./build.sh <debug|release>`


USAGE
----------

Produce:

`./IPCTest producer <message_size_bytes>`

Consumer:

`./IPCTest consumer`

To stop producer/consumer process type `q` or send `SIGTERM` signal to the process, and it will exit gracefully.

IMPLEMENTATION OVERVIEW
-------------------------------------------

The message transfer is implememted using shared memory with non blocking ring buffer.
`epoll` is used to allow pause/unpause the processes using signals(SIGUSR1) or user input.
Dedicated thread is created to prind the speed of data transfering in both processes.

Producer generates rundom buffer of required size adds checksum and sequence number and puts it to the shared memory buffer.
Consumer reads the message verifies checksum and sequence number.

Producer stops putting the messages if the buffer is full. Consumer stops reading the messages if the buffer is empty.

The implementation supports variable size of messages.


## Max reached speed with 2048 bytes message size:

![max_speed](docs/max_speed.png)


## Producer profiling ([full file](docs/callgrind.out.producer))

![producer_profiling](docs/producer_profiling.png)


## Consumer profiling ([full file](docs/callgrind.out.consumer))

![consumer_profiling](docs/consumer_profiling.png)


SOURCE CODE STRUCTURE
-----------------------------------------

`/docs`

Documentation, pictures.


`/src/crc32`

CRC32 calculation implementation


`/src/errors`

Contains the definition of custom exception types.


`/src/generator`

Rundom buffer generator.


`/src/poll`

Contains the implementation of the wrapper for `epoll`.
To add the custom pollable object it's needed to inherit the
`IPollable` class and to implement its interface.


`/src/ring_buffer`

Contains shared memory ring buffer implementation.

`/src/service`

Contains producer/consumer services implementation along with signal/input handlers.

`/src/utils`

Contains utils implementation
