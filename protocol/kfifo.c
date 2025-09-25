#include "kfifo.h"

#ifndef smp_wmb
#define smp_wmb()
#endif

#define is_power_of_2(x) ((x) != 0 && (((x) & ((x) - 1)) == 0))
#define min(a, b)        (((a) < (b)) ? (a) : (b))
#define max(a, b)        (((a) > (b)) ? (a) : (b))

int fifo_init(fifo_t *fifo, void *buffer, unsigned int size, unsigned int esize)
{
    size /= esize;

    if (!is_power_of_2(size)) {
        return -1;
    }

    fifo->in    = 0;
    fifo->out   = 0;
    fifo->esize = esize;
    fifo->data  = buffer;

    if (size < 2) {
        fifo->mask = 0;
        return -1;
    }
    fifo->mask = size - 1;
    return 0;
}

void fifo_reset(fifo_t *fifo)
{
    fifo->in  = 0;
    fifo->out = 0;
}

static void fifo_copy_in(fifo_t *fifo, const void *src, unsigned int len, unsigned int off)
{
    unsigned int size  = fifo->mask + 1;
    unsigned int esize = fifo->esize;
    unsigned int l;

    off &= fifo->mask;
    if (esize != 1) {
        off *= esize;
        size *= esize;
        len *= esize;
    }
    l = min(len, size - off);

    memcpy((unsigned char *)fifo->data + off, src, l);
    memcpy(fifo->data, (unsigned char *)src + l, len - l);
    /*
     * make sure that the data in the fifo is up to date before
     * incrementing the fifo->in index counter
     */
    smp_wmb();
}

unsigned int fifo_in_byte(fifo_t *fifo, unsigned char data)
{
    if (fifo_is_full(fifo)) {
        return 0;
    }

    unsigned int off = fifo->in;
    off &= fifo->mask;

    *((unsigned char *)(fifo->data) + off) = data;
    fifo->in++;
    return 1;
}

unsigned int fifo_in(fifo_t *fifo, const void *buf, unsigned int len)
{
    unsigned int l;

    l = fifo_unused(fifo);
    if (len > l) {
        len = l;
    }

    fifo_copy_in(fifo, buf, len, fifo->in);
    fifo->in += len;
    return len;
}

static void fifo_copy_out(fifo_t *fifo, void *dst, unsigned int len, unsigned int off)
{
    unsigned int size  = fifo->mask + 1;
    unsigned int esize = fifo->esize;
    unsigned int l;

    off &= fifo->mask;
    if (esize != 1) {
        off *= esize;
        size *= esize;
        len *= esize;
    }
    l = min(len, size - off);

    memcpy(dst, (unsigned char *)fifo->data + off, l);
    memcpy((unsigned char *)dst + l, fifo->data, len - l);
    /*
     * make sure that the data is copied before
     * incrementing the fifo->out index counter
     */
    smp_wmb();
}

unsigned int fifo_out_peek(fifo_t *fifo, void *buf, unsigned int len)
{
    unsigned int l;

    l = fifo->in - fifo->out;
    if (len > l) {
        len = l;
    }

    fifo_copy_out(fifo, buf, len, fifo->out);
    return len;
}

unsigned int fifo_out(fifo_t *fifo, void *buf, unsigned int len)
{
    len = fifo_out_peek(fifo, buf, len);
    fifo->out += len;
    return len;
}

unsigned int fifo_in_entirely(fifo_t *fifo, const void *buf, unsigned int len)
{
    unsigned int l;

    l = fifo_unused(fifo);

    if (len > l) {
        return 0;
    }

    fifo_copy_in(fifo, buf, len, fifo->in);
    fifo->in += len;
    return len;
}

unsigned int fifo_peek_entirely(fifo_t *fifo, void *buf, unsigned int len)
{
    unsigned int l;

    l = fifo->in - fifo->out;

    if (len > l) {
        return 0;
    }

    fifo_copy_out(fifo, buf, len, fifo->out);
    return len;
}

unsigned int fifo_out_entirely(fifo_t *fifo, void *buf, unsigned int len)
{
    unsigned int l;

    l = fifo->in - fifo->out;

    if (len > l) {
        return 0;
    }

    fifo_copy_out(fifo, buf, len, fifo->out);
    fifo->out += len;
    return len;
}

int fifo_pop(fifo_t *fifo, unsigned int len)
{
    unsigned int l, out;

    l = fifo->in - fifo->out;
    if (len > l) {
        return -1;
    }

    out = fifo->out & fifo->mask;
    fifo->out += len;

    return out;
}

int fifo_push(fifo_t *fifo, unsigned int len)
{
    unsigned int l, in;

    l = fifo_unused(fifo);
    if (len > l) {
        return -1;
    }

    in = fifo->in & fifo->mask;
    fifo->in += len;

    return in;
}
