#include "buffer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    const char greeting[] = "Hello";
    const char suffix[] = ", CDS!";
    cds_buffer_return_t created = cds_buffer_create(sizeof(greeting), NULL);
    if (created.status != CDS_OK) {
        fprintf(stderr, "%s\n", cds_status_string(created.status));
        return EXIT_FAILURE;
    }

    cds_buffer_t *message = created.buffer;
    memcpy(message->buffer, greeting, sizeof(greeting));

    /* Keep the original handle on failure. The two strings share one terminator. */
    size_t length = message->size - 1;
    cds_buffer_return_t resized = cds_buffer_resize(message, length + sizeof(suffix));
    if (resized.status != CDS_OK) {
        fprintf(stderr, "%s\n", cds_status_string(resized.status));
        cds_buffer_destroy(message);
        return EXIT_FAILURE;
    }

    /* Resize may move the bytes. Obtain the data pointer after it succeeds. */
    char *text = resized.buffer->buffer;
    memcpy(text + length, suffix, sizeof(suffix));
    puts(text);

    return cds_buffer_destroy(resized.buffer) == CDS_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
