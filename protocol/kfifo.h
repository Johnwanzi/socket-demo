#ifndef __KFIFO_H_
#define __KFIFO_H_

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* fifo struct */
typedef struct __fifo {
    unsigned int in;
    unsigned int out;
    unsigned int mask;
    unsigned int esize;
    void	 *data;
} fifo_t;

/**
 * @brief calculate the used elements in a fifo
 * @param fifo: address of the fifo to be used
 *
 * @return unused elements number
 */
static inline unsigned int fifo_used(fifo_t *fifo)
{
    return (fifo->in - fifo->out);
}

/**
 * @brief calculate the unused elements in a fifo
 * @param fifo: address of the fifo to be used
 *
 * @return unused elements number
 */
static inline unsigned int fifo_unused(fifo_t *fifo)
{
    return (fifo->mask + 1) - (fifo->in - fifo->out);
}

/**
 * @brief returns true if the fifo is full
 * @param fifo: address of the fifo to be used
 *
 * @return true if the fifo is full
 */
static inline unsigned int fifo_is_full(fifo_t *fifo)
{
    return ((fifo->in - fifo->out) > fifo->mask);
}

/**
 * @brief returns true if the fifo is empty
 * @param fifo: address of the fifo to be used
 *
 * @return true if the fifo is empty
 */
static inline unsigned int fifo_is_empty(fifo_t *fifo)
{
    return (fifo->in == fifo->out);
}

/**
 * @brief fifo_init - initialize a fifo using a preallocated buffer
 *
 * @param fifo: the fifo to assign the buffer
 * @param buffer: the preallocated buffer to be used
 * @param size: the size of the internal buffer, this have to be a power of 2
 * @param esize: element size
 *
 * @note The number of elements will be rounded-up to a power of 2.
 *
 * @return 0 if no error, otherwise an error code.
 */
int fifo_init(fifo_t *fifo, void *buffer, unsigned int size, unsigned int esize);


/**
 * @brief removes the entire fifo content
 * @param fifo: address of the fifo to be used
 *
 * @note usage of fifo_reset() is dangerous. It should be only called when the
 * fifo is exclusived locked or when it is secured that no other thread is
 * accessing the fifo.
 */
void fifo_reset(fifo_t *fifo);


/**
 * @brief fifo_in - put data into the fifo
 *
 * @param fifo: address of the fifo to be used
 * @param buf: the data to be added
 * @param len: number of elements to be added
 *
 * @return the number of copied elements.
 *
 * @note with only one concurrent reader and one concurrent
 * writer, you don't need extra locking to use these funtion
 */
unsigned int fifo_in(fifo_t *fifo, const void *buf, unsigned int len);

/**
 * @brief gets some data from the fifo
 *
 * @param fifo: address of the fifo to be used
 * @param buf: pointer to the storage buffer
 * @param len: max. number of elements to get
 *
 * @return the number of copied elements.
 *
 * @note The data is not removed from the fifo.
 * @note with only one concurrent reader and one concurrent
 * writer, you don't need extra locking to use these macro.
 */
unsigned int fifo_out_peek(fifo_t *fifo, void *buf, unsigned int len);

/**
 * @brief gets some data from the fifo
 *
 * @param fifo: address of the fifo to be used
 * @param buf: pointer to the storage buffer
 * @param len: max. number of elements to get
 *
 * @return the number of copied elements.
 *
 * @note with only one concurrent reader and one concurrent
 * writer, you don't need extra locking to use these macro.
 */
unsigned int fifo_out(fifo_t *fifo, void *buf, unsigned int len);

/**
 * @brief put data into the fifo
 *
 * @param fifo: address of the fifo to be used
 * @param buf: the data to be added
 * @param len: number of elements to be added
 *
 * @return the number of copied elements.
 *
 * @note if not enough data, copy is ingnored and return
 * @note with only one concurrent reader and one concurrent
 * writer, you don't need extra locking to use these funtion
 */
unsigned int fifo_in_entirely(fifo_t *fifo, const void *buf, unsigned int len);

/**
 * @brief get data from the fifo
 *
 * @param fifo: address of the fifo to be used
 * @param buf: the data to be added
 * @param len: max. number of elements to get
 *
 * @return the number of copied elements.
 *
 * @note if not enough data, copy is ingnored and return
 * @note with only one concurrent reader and one concurrent
 * writer, you don't need extra locking to use these funtion
 */
unsigned int fifo_out_entirely(fifo_t *fifo, void *buf, unsigned int len);

/**
 * @brief get data from the fifo
 *
 * @param fifo: address of the fifo to be used
 * @param buf: the data to be added
 * @param len: max. number of elements to get
 *
 * @return the number of copied elements.
 *
 * @note The data is not removed from the fifo.
 * @note if not enough data, copy is ingnored and return
 * @note with only one concurrent reader and one concurrent
 * writer, you don't need extra locking to use these funtion
 */
unsigned int fifo_peek_entirely(fifo_t *fifo, void *buf, unsigned int len);

/**
 * @brief pop data without copyout
 *
 * @param fifo: address of the fifo to be used
 * @param len: max. number of elements to get
 *
 * @return -1 if not enough data, otherwise the number of copied elements.
 *
 * @note with only one concurrent reader and one concurrent
 * writer, you don't need extra locking to use these funtion
 */
int fifo_pop(fifo_t *fifo, unsigned int len);

/**
 * @brief push data without copyin
 *
 * @param fifo: address of the fifo to be used
 * @param len: max. number of elements to get
 *
 * @return -1 if not enough space, otherwise the number of copied elements.
 *
 * @note with only one concurrent reader and one concurrent
 * writer, you don't need extra locking to use these funtion
 */
int fifo_push(fifo_t *fifo, unsigned int len);

/**
 * @brief fifo_in - put byte into the fifo
 *
 * @param fifo: address of the fifo to be used
 * @param data: the byte to be added
 *
 * @return the number of copied elements.
 *
 * @note with only one concurrent reader and one concurrent
 * writer, you don't need extra locking to use these funtion
 */
unsigned int fifo_in_byte(fifo_t *fifo, unsigned char data);

#endif
