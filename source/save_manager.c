#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>

#include "save_manager.h"
#include "sfo.h"

static int ps4sm_is_valid_title_id(const char *value, size_t value_size)
{
    size_t i;

    if (!value || value_size < 9)
        return 0;

    for (i = 0; i < 9; i++)
    {
        unsigned char c = (unsigned char)value[i];
        if (!isalnum(c) && c != '_')
            return 0;
    }

    return 1;
}

static int ps4sm_join_sfo_path(char *dst, size_t dst_size, const char *save_path)
{
    size_t len;
    int written;

    if (!dst || dst_size == 0 || !save_path || !save_path[0])
        return 0;

    len = strlen(save_path);
    if (len && save_path[len - 1] == '/')
        written = snprintf(dst, dst_size, "%ssce_sys/param.sfo", save_path);
    else
        written = snprintf(dst, dst_size, "%s/sce_sys/param.sfo", save_path);

    return written > 0 && (size_t)written < dst_size;
}

ps4sm_result_t ps4sm_inspect_save(const save_entry_t *entry,
                                  ps4sm_save_info_t *out_info)
{
    sfo_context_t *sfo = NULL;
    u8 *title_id_value = NULL;
    u8 *app_ver_value = NULL;
    size_t title_id_size = 0;
    size_t app_ver_size = 0;
    ps4sm_result_t result = PS4SM_ERR_BAD_SFO;

    if (!entry || !out_info || !entry->path)
        return PS4SM_ERR_ARGUMENT;

    memset(out_info, 0, sizeof(*out_info));

    if (!(entry->flags & SAVE_FLAG_PS4) || (entry->flags & SAVE_FLAG_VMC))
        return PS4SM_ERR_NOT_PS4;

    if (!ps4sm_join_sfo_path(out_info->param_sfo_path,
                             sizeof(out_info->param_sfo_path),
                             entry->path))
        return PS4SM_ERR_ARGUMENT;

    if (access(out_info->param_sfo_path, F_OK) != 0)
        return PS4SM_ERR_NO_SFO;

    out_info->has_param_sfo = 1;

    sfo = sfo_alloc();
    if (!sfo)
        return PS4SM_ERR_BAD_SFO;

    if (sfo_read(sfo, out_info->param_sfo_path) < 0)
        goto cleanup;

    title_id_value = sfo_get_param_value(sfo, "TITLE_ID");
    title_id_size = sfo_get_param_max_length(sfo, "TITLE_ID");

    if (!title_id_value || !ps4sm_is_valid_title_id((const char *)title_id_value,
                                                     title_id_size))
    {
        result = PS4SM_ERR_TITLE_ID;
        goto cleanup;
    }

    memcpy(out_info->title_id, title_id_value, 9);
    out_info->title_id[9] = '\0';

    app_ver_value = sfo_get_param_value(sfo, "APP_VER");
    app_ver_size = sfo_get_param_max_length(sfo, "APP_VER");
    if (app_ver_value && app_ver_size)
    {
        size_t copy_size = app_ver_size;
        if (copy_size >= sizeof(out_info->app_ver))
            copy_size = sizeof(out_info->app_ver) - 1;

        memcpy(out_info->app_ver, app_ver_value, copy_size);
        out_info->app_ver[copy_size] = '\0';
    }

    out_info->title_id_matches_entry =
        (entry->title_id && strcmp(entry->title_id, out_info->title_id) == 0) ? 1 : 0;

    result = PS4SM_OK;

cleanup:
    if (sfo)
        sfo_free(sfo);

    return result;
}

ps4sm_result_t ps4sm_validate_source(const save_entry_t *entry,
                                     ps4sm_save_info_t *out_info)
{
    ps4sm_result_t result;

    result = ps4sm_inspect_save(entry, out_info);
    if (result != PS4SM_OK)
        return result;

    if (!out_info->title_id_matches_entry)
        return PS4SM_ERR_MISMATCH;

    return PS4SM_OK;
}
