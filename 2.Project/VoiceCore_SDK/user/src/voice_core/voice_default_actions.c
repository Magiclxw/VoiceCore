#include "voice_default_actions.h"

#include <stddef.h>
#include <string.h>

/*
 * ============================================================================
 * Product-specific default voice command actions
 * ============================================================================
 *
 * The generic firmware has no default voice command operations. Commands
 * without a host-saved custom action are ignored unless they are platform
 * fixed commands (wake/exit/keep-awake/auto-click/unlock).
 *
 * Developers can add defaults below, for example:
 *
 *   #include "analog_device.h"
 *
 *   static bool my_copy_action(const char *cmd) {
 *       (void)cmd;
 *       return exec_global_cmd("copy");
 *   }
 *
 *   static const voice_default_action_t s_default_actions[] = {
 *       { "copy", my_copy_action },
 *       { NULL, NULL }
 *   };
 *
 * Keep the { NULL, NULL } terminator at the end.
 */
static const voice_default_action_t s_default_actions[] = {
    /* Add product-specific { "cmd", handler } entries here. */
    { NULL, NULL }
};

bool voice_default_action_execute(const char *cmd)
{
    size_t i;

    if (cmd == NULL) {
        return false;
    }
    for (i = 0; s_default_actions[i].cmd != NULL; i++) {
        if (strcmp(s_default_actions[i].cmd, cmd) == 0) {
            if (s_default_actions[i].handler == NULL) {
                return false;
            }
            return s_default_actions[i].handler(cmd);
        }
    }
    return false;
}
