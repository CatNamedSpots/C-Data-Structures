#include "status.h"

const char *cds_status_string(cds_status_t status) {
    switch (status) {
        case CDS_OK:
            return "Success";

        case CDS_ERROR_INVALID_ARGUMENT:
            return "Invalid argument";

        case CDS_ERROR_OUT_OF_MEMORY:
            return "Out of memory";

        case CDS_ERROR_OUT_OF_BOUNDS:
            return "Out of bounds";

        case CDS_ERROR_OVERFLOW:
            return "Arithmetic overflow";

        default:
            return "Unknown status";
    }
}
