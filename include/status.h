#ifndef CDS_STATUS_H
#define CDS_STATUS_H

/** @brief Operation outcome shared by CDS APIs. */
typedef enum {
    CDS_OK = 0,                 /**< Operation succeeded. */
    CDS_ERROR_INVALID_ARGUMENT, /**< An argument violates the operation's contract. */
    CDS_ERROR_OUT_OF_MEMORY,    /**< The allocator could not supply the requested storage. */
    CDS_ERROR_OUT_OF_BOUNDS,    /**< A requested index or range exceeds valid bounds. */
    CDS_ERROR_OVERFLOW          /**< An arithmetic result is outside its representable range. */
} cds_status_t;

/**
 * @brief Look up a human-readable description of a status.
 * @param status Status code to describe.
 * @return Borrowed read-only string with static lifetime. Unrecognised values
 *         return "Unknown status". The function is safe to call concurrently.
 */
const char *cds_status_string(cds_status_t status);

#endif
