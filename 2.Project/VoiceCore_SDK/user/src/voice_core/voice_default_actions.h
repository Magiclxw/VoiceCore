#ifndef VOICE_DEFAULT_ACTIONS_H
#define VOICE_DEFAULT_ACTIONS_H

#include <stdbool.h>

/*
 * Optional project-specific default action for a voice command.
 *
 * The generic VoiceCore firmware intentionally ships with no default voice
 * command operations. Add entries to s_default_actions in
 * voice_default_actions.c to provide defaults for your product.
 *
 * Custom combo/macro actions saved by the host still take precedence.
 */
typedef bool (*voice_default_action_fn)(const char *cmd);

typedef struct {
    const char *cmd;
    voice_default_action_fn handler;
} voice_default_action_t;

/* Returns true when a developer-defined default action handled the command. */
bool voice_default_action_execute(const char *cmd);

#endif /* VOICE_DEFAULT_ACTIONS_H */
