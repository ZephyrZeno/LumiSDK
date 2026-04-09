/**
 * service.c - Lightweight event bus for LumiOS services
 * Copyright 2026 Lumi Team. Apache-2.0
 */

#include "lumiapp.h"

#include <stdlib.h>
#include <string.h>

#define MAX_EVENT_SUBSCRIBERS 128

typedef struct {
    char *channel;
    char *type;
    lumi_event_cb callback;
    void *userdata;
} lumi_event_subscription_t;

static lumi_event_subscription_t g_subscribers[MAX_EVENT_SUBSCRIBERS];
static int g_subscriber_count = 0;

static char *dup_string(const char *value) {
    size_t len;
    char *copy;

    if (!value) {
        return NULL;
    }

    len = strlen(value);
    copy = (char *)malloc(len + 1);
    if (!copy) {
        return NULL;
    }

    memcpy(copy, value, len + 1);
    return copy;
}

static bool field_matches(const char *pattern, const char *value) {
    if (!pattern || pattern[0] == '\0') {
        return true;
    }
    if (!value) {
        return false;
    }
    return strcmp(pattern, value) == 0;
}

lumi_result_t lumi_event_subscribe(const char *channel,
                                   const char *type,
                                   lumi_event_cb cb,
                                   void *userdata) {
    lumi_event_subscription_t *slot;

    if (!channel || channel[0] == '\0' || !type || type[0] == '\0' || !cb) {
        return LUMI_ERR_INVALID;
    }
    if (g_subscriber_count >= MAX_EVENT_SUBSCRIBERS) {
        return LUMI_ERR_NOMEM;
    }

    slot = &g_subscribers[g_subscriber_count];
    slot->channel = dup_string(channel);
    slot->type = dup_string(type);
    if (!slot->channel || !slot->type) {
        free(slot->channel);
        free(slot->type);
        slot->channel = NULL;
        slot->type = NULL;
        return LUMI_ERR_NOMEM;
    }

    slot->callback = cb;
    slot->userdata = userdata;
    g_subscriber_count++;
    return LUMI_OK;
}

lumi_result_t lumi_event_publish(const lumi_event_t *event) {
    if (!event || !event->channel || !event->type) {
        return LUMI_ERR_INVALID;
    }

    lumi_log(LUMI_LOG_INFO,
             "event",
             "Publish: channel=%s type=%s source=%s",
             event->channel,
             event->type,
             event->source_app ? event->source_app : "(system)");

    for (int i = 0; i < g_subscriber_count; i++) {
        lumi_event_subscription_t *subscription = &g_subscribers[i];

        if (!field_matches(subscription->channel, event->channel) ||
            !field_matches(subscription->type, event->type)) {
            continue;
        }

        subscription->callback(event, subscription->userdata);
    }

    return LUMI_OK;
}
