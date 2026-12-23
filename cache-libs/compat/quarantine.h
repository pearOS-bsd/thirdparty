/* pearOS shim (BSD-2-Clause) for <quarantine.h> (libquarantine, not in the SDK), from libsystem/src/copyfile-removefile/shim.
 * The DOWNLOAD, SANDBOX and TRANSLOCATE values, used by libarchive, are NOT verified against Apple's library.
 *  The functions are real exports of
 * libSystem (libquarantine); declared here as copyfile uses them.  QTN_FLAG_DO_NOT_TRANSLOCATE and QTN_SERIALIZED_DATA_MAX
 * are from memory of Apple's header and NOT yet verified against the system library. */
#ifndef PEAR_QUARANTINE_H
#define PEAR_QUARANTINE_H
#include <stdint.h>
#include <stddef.h>
/* Apple's header renames every function with a leading underscore: the system libquarantine exports _qtn_* (CI probe:
 * dyld_info -exports shows __qtn_error, __qtn_file_alloc ...).  _qtn_xattr_name is a char array (2 bytes after _qtn_label_name). */
#define qtn_error _qtn_error
#define qtn_file_alloc _qtn_file_alloc
#define qtn_file_free _qtn_file_free
#define qtn_file_clone _qtn_file_clone
#define qtn_file_init_with_fd _qtn_file_init_with_fd
#define qtn_file_init_with_path _qtn_file_init_with_path
#define qtn_file_init_with_data _qtn_file_init_with_data
#define qtn_file_apply_to_fd _qtn_file_apply_to_fd
#define qtn_file_to_data _qtn_file_to_data
#define qtn_file_get_flags _qtn_file_get_flags
#define qtn_file_set_flags _qtn_file_set_flags
typedef struct _qtn_file *qtn_file_t;
#define QTN_SERIALIZED_DATA_MAX 1024
#define QTN_FLAG_DOWNLOAD 0x0001
#define QTN_FLAG_SANDBOX 0x0002
#define QTN_FLAG_TRANSLOCATE 0x0080
#define QTN_FLAG_DO_NOT_TRANSLOCATE 0x0100
#define qtn_file_apply_to_path _qtn_file_apply_to_path
#define qtn_file_get_timestamp _qtn_file_get_timestamp
#define qtn_file_set_timestamp _qtn_file_set_timestamp
extern const char _qtn_xattr_name[];
#define qtn_xattr_name _qtn_xattr_name
extern qtn_file_t qtn_file_alloc(void);
extern void qtn_file_free(qtn_file_t);
extern qtn_file_t qtn_file_clone(const qtn_file_t);
extern int qtn_file_init_with_fd(qtn_file_t, int);
extern int qtn_file_init_with_path(qtn_file_t, const char *);
extern int qtn_file_init_with_data(qtn_file_t, const void *, size_t);
extern int qtn_file_apply_to_fd(const qtn_file_t, int);
extern int qtn_file_to_data(const qtn_file_t, char *, size_t *);
extern uint32_t qtn_file_get_flags(const qtn_file_t);
extern int qtn_file_set_flags(qtn_file_t, uint32_t);
extern char *qtn_error(int);
extern int qtn_file_apply_to_path(const qtn_file_t, const char *);
extern int64_t qtn_file_get_timestamp(const qtn_file_t);
extern int qtn_file_set_timestamp(qtn_file_t, int64_t);
#endif
