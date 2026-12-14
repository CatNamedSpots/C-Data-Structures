#ifndef CDS_STATUS_H
#define CDS_STATUS_H

typedef enum {
    CDS_OK = 0,
    CDS_ERROR_INVALID_ARGUMENT,
    CDS_ERROR_OUT_OF_MEMORY,
    CDS_ERROR_OUT_OF_BOUNDS,
    CDS_ERROR_OVERFLOW
} cds_status_t;

const char *cds_status_string(cds_status_t status);

#endif
