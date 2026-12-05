#ifndef PS4_SAVE_MANAGER_H
#define PS4_SAVE_MANAGER_H

#include <stddef.h>
#include <stdint.h>
#include "saves.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PS4SM_TITLE_ID_LEN 10
#define PS4SM_APP_VER_LEN  16
#define PS4SM_PATH_LEN     512

typedef enum
{
    PS4SM_OK = 0,
    PS4SM_ERR_ARGUMENT = -1,
    PS4SM_ERR_NOT_PS4 = -2,
    PS4SM_ERR_NO_SFO = -3,
    PS4SM_ERR_BAD_SFO = -4,
    PS4SM_ERR_TITLE_ID = -5,
    PS4SM_ERR_MISMATCH = -6
} ps4sm_result_t;

typedef struct
{
    char title_id[PS4SM_TITLE_ID_LEN];
    char app_ver[PS4SM_APP_VER_LEN];
    char param_sfo_path[PS4SM_PATH_LEN];
    uint8_t has_param_sfo;
    uint8_t title_id_matches_entry;
} ps4sm_save_info_t;

/*
 * Reads metadata only. This function never writes to a save.
 * entry->path must point to a directory containing sce_sys/param.sfo.
 */
ps4sm_result_t ps4sm_inspect_save(const save_entry_t *entry,
                                  ps4sm_save_info_t *out_info);

/*
 * Read-only safety check before any later operation.
 * It verifies that param.sfo is readable and its TITLE_ID matches the
 * selected Apollo entry. It does not prove cross-region compatibility.
 */
ps4sm_result_t ps4sm_validate_source(const save_entry_t *entry,
                                     ps4sm_save_info_t *out_info);

#ifdef __cplusplus
}
#endif

#endif
