# Voice command action extension

The voice recognition/mode pipeline is separate from product-specific actions.

## Execution order

For a recognized, mode-allowed voice command:

1. **Host custom action** – combo/macro saved by the PC tool (`VA_XX` flash records).
2. **Developer default action** – optional table in `voice_default_actions.c`.
3. **No operation** – the generic firmware returns "ignored" and performs no action.

## Platform fixed commands

These are handled by the platform and are not part of the default action table:

- `wakeup_uni` / `exitUni`
- `toKeepAwake`
- `toAutoClick`
- `inputPassword` (unlock computer)
- `toMacro`

## Adding a project default action

Edit `voice_default_actions.c`:

```c
#include "analog_device.h"

static bool my_copy_action(const char *cmd)
{
    (void)cmd;
    return exec_global_cmd("copy");
}

static const voice_default_action_t s_default_actions[] = {
    { "copy", my_copy_action },
    { NULL, NULL }
};
```

Keep the `{ NULL, NULL }` terminator.

## Notes

- The default table ships empty. A fresh generic firmware performs no action for
  ordinary voice commands unless the host saved a custom combo/macro or the
  developer added a default.
- Host-saved custom actions always take precedence over developer defaults.
- Voice modes are applied before custom/default actions.
