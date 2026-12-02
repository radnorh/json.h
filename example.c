#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define JSON_IMPLEMENTATION
#include "json.h"

static const char example_json[] =
"{\n"
"    \"input\": {\n"
"        \"up\": [\"w\", \"k\", \"up\"],\n"
"        \"down\": [\"s\", \"j\", \"down\"],\n"
"        \"left\": [\"a\", \"h\", \"left\"],\n"
"        \"right\": [\"d\", \"l\", \"right\"]\n"
"    },\n"
"\n"
"    \"window\": {\n"
"        \"position\": {\n"
"            \"x\": 10,\n"
"            \"y\": 20\n"
"        },\n"
"\n"
"        \"size\": {\n"
"            \"width\": 640,\n"
"            \"height\": 480\n"
"        },\n"
"\n"
"        \"title\": \"\\u041f\\u0440\\u0438\\u0432\\u0435\\u0442, \\ud83c\\udf0d!\"\n"
"    },\n"
"}";

static bool json_strcmp(const struct json *json, const char *string) {
    return strlen(string) == json->length && memcmp(string, json->source, json->length) == 0;
}

static void parse_keybindings(const struct json *array, const struct json *action) {
    printf("Keybindings for action \"%.*s\": ", (int)action->length, action->source);

    const struct json *iter = array + 1, *element;
    for (bool comma = false; json_iterate_array(&iter, &element); comma = true) {
        if (element->type == JSON_STRING) {
            if (comma)
                printf(", ");

            printf("\"%.*s\"", (int)element->length, element->source);
        }
    }

    printf("\n");
}

static void parse_input(const struct json *object) {
    const struct json *iter = object + 1, *key, *value;
    while (json_iterate_object(&iter, &key, &value)) {
        if (value->type != JSON_ARRAY)
            continue;

        if (json_strcmp(key, "up") || json_strcmp(key, "down") ||
            json_strcmp(key, "left") || json_strcmp(key, "right"))
            parse_keybindings(value, key);
    }
}

static void parse_window_position(const struct json *object) {
    const struct json *iter = object + 1, *key, *value;
    while (json_iterate_object(&iter, &key, &value)) {
        if (json_strcmp(key, "x") && value->type == JSON_NUMBER)
            printf("Window position on X-axis: %i\n", atoi(value->source));

        if (json_strcmp(key, "y") && value->type == JSON_NUMBER)
            printf("Window position on Y-axis: %i\n", atoi(value->source));
    }
}

static void parse_window_size(const struct json *object) {
    const struct json *iter = object + 1, *key, *value;
    while (json_iterate_object(&iter, &key, &value)) {
        if (json_strcmp(key, "width") && value->type == JSON_NUMBER)
            printf("Window width: %i\n", atoi(value->source));

        if (json_strcmp(key, "height") && value->type == JSON_NUMBER)
            printf("Window height: %i\n", atoi(value->source));
    }
}

static void parse_window(const struct json *object) {
    const struct json *iter = object + 1, *key, *value;
    while (json_iterate_object(&iter, &key, &value)) {
        if (json_strcmp(key, "position") && value->type == JSON_OBJECT)
            parse_window_position(value);

        if (json_strcmp(key, "size") && value->type == JSON_OBJECT)
            parse_window_size(value);

        if (json_strcmp(key, "title") && value->type == JSON_STRING) {
            char unescaped[64];
            size_t length = json_unescape(value, unescaped, sizeof(unescaped));
            if (length > sizeof(unescaped))
                fprintf(stderr, "W: Window title is too long and will be truncated\n");

            printf("Window title: \"%.*s\"\n", (int)length, unescaped);
        }
    }
}

static void parse_root(const struct json *object) {
    const struct json *iter = object + 1, *key, *value;
    while (json_iterate_object(&iter, &key, &value)) {
        if (json_strcmp(key, "input") && value->type == JSON_OBJECT)
            parse_input(value);

        if (json_strcmp(key, "window") && value->type == JSON_OBJECT)
            parse_window(value);
    }
}

int main(void) {
    enum { TOKEN_COUNT = 1024 };
    struct json root[TOKEN_COUNT];
    size_t count = json_parse(root, TOKEN_COUNT, example_json);

    if (count == 0) {
        size_t line, column;
        json_location(root, example_json, &line, &column);
        fprintf(
            stderr,
            "E: Syntax error at line %zu, column %zu\n",
            line,
            column
        );
        exit(EXIT_FAILURE);
    }

    if (count > TOKEN_COUNT) {
        fprintf(
            stderr,
            "E: Tokens array is too small (%i) to fit all tokens (%zu)\n",
            TOKEN_COUNT,
            count
        );
        exit(EXIT_FAILURE);
    }

    printf("Used %zu tokens\n", count);

    if (root->type == JSON_OBJECT)
        parse_root(root);
}
