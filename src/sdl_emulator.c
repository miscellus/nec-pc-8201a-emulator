#include "sdl_emulator.h"

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

#include "cpu_8085.c"
#include "pc8201_arch.c"

#ifdef TARGET_DESKTOP

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    int x, y, w, h; /* Bottom-up OpenGL viewport coordinates (y = 0 at bottom) */
} IntRect;

typedef struct {
    float x, y, w, h;
} FloatRect;

static inline bool PointInsideFloatRect(float x, float y, FloatRect rect) {
    return x >= rect.x && x < rect.x + rect.w
        && y >= rect.y && y < rect.y + rect.h;
}

typedef struct {
    bool is_y;
    float percentage;
} LayAxisSplit;

typedef struct {
    IntRect lcd_rect;
    IntRect code_rect;
    IntRect reg_rect;
    IntRect mem_rect;
} Layout;

#include "gl_loader.c"
#include "debugger.c"

static void handle_sdl_key(const SDL_KeyboardEvent *event, Dbg *dbg) {
    //      col0 col1 col2 col3 col4 col5 col6 col7
    //
    // row0   z    x    c    v    b    n    m    l
    // row1   a    s    d    f    g    h    j    k
    // row2   q    w    e    r    t    y    u    i
    // row3   o    p   (@^) (\|) (,<) (.>) (/?) (]})
    // row4  (1!) (2") (3#) (4$) (5%) (6&) (7') (8()
    // row5  (9)) (0-) (;+) (:*) (_=) ([{) <sp> ins
    // row6   bs   up   dn   lf   rg  tab  esc  ret
    // row7   f1   f2   f3   f4   f5            stop
    // row8  shft ctrl grph      caps           

    int row = -1;
    int col = -1;

    switch (event->scancode) {
        // Row 0: z, x, c, v, b, n, m, l
        case SDL_SCANCODE_Z: row = 0; col = 0; break;
        case SDL_SCANCODE_X: row = 0; col = 1; break;
        case SDL_SCANCODE_C: row = 0; col = 2; break;
        case SDL_SCANCODE_V: row = 0; col = 3; break;
        case SDL_SCANCODE_B: row = 0; col = 4; break;
        case SDL_SCANCODE_N: row = 0; col = 5; break;
        case SDL_SCANCODE_M: row = 0; col = 6; break;
        case SDL_SCANCODE_L: row = 0; col = 7; break;

        // Row 1: a, s, d, f, g, h, j, k
        case SDL_SCANCODE_A: row = 1; col = 0; break;
        case SDL_SCANCODE_S: row = 1; col = 1; break;
        case SDL_SCANCODE_D: row = 1; col = 2; break;
        case SDL_SCANCODE_F: row = 1; col = 3; break;
        case SDL_SCANCODE_G: row = 1; col = 4; break;
        case SDL_SCANCODE_H: row = 1; col = 5; break;
        case SDL_SCANCODE_J: row = 1; col = 6; break;
        case SDL_SCANCODE_K: row = 1; col = 7; break;

        // Row 2: q, w, e, r, t, y, u, i
        case SDL_SCANCODE_Q: row = 2; col = 0; break;
        case SDL_SCANCODE_W: row = 2; col = 1; break;
        case SDL_SCANCODE_E: row = 2; col = 2; break;
        case SDL_SCANCODE_R: row = 2; col = 3; break;
        case SDL_SCANCODE_T: row = 2; col = 4; break;
        case SDL_SCANCODE_Y: row = 2; col = 5; break;
        case SDL_SCANCODE_U: row = 2; col = 6; break;
        case SDL_SCANCODE_I: row = 2; col = 7; break;

        // Row 3: o, p, (@^), (\|), (,<), (.>), (/^), (]})
        case SDL_SCANCODE_O:            row = 3; col = 0; break;
        case SDL_SCANCODE_P:            row = 3; col = 1; break;
        case SDL_SCANCODE_GRAVE:        row = 3; col = 2; break;
        case SDL_SCANCODE_BACKSLASH:    row = 3; col = 3; break;
        case SDL_SCANCODE_COMMA:        row = 3; col = 4; break;
        case SDL_SCANCODE_PERIOD:       row = 3; col = 5; break;
        case SDL_SCANCODE_SLASH:        row = 3; col = 6; break;
        case SDL_SCANCODE_RIGHTBRACKET: row = 3; col = 7; break;

        // Row 4: (1!), (2"), (3#), (4$), (5%), (6&), (7'), (8()
        case SDL_SCANCODE_1: row = 4; col = 0; break;
        case SDL_SCANCODE_2: row = 4; col = 1; break;
        case SDL_SCANCODE_3: row = 4; col = 2; break;
        case SDL_SCANCODE_4: row = 4; col = 3; break;
        case SDL_SCANCODE_5: row = 4; col = 4; break;
        case SDL_SCANCODE_6: row = 4; col = 5; break;
        case SDL_SCANCODE_7: row = 4; col = 6; break;
        case SDL_SCANCODE_8: row = 4; col = 7; break;

        // Row 5: (9)), (0-), (;+), (:*), (_=), ([{), <sp>, ins
        case SDL_SCANCODE_9:           row = 5; col = 0; break;
        case SDL_SCANCODE_0:           row = 5; col = 1; break;
        case SDL_SCANCODE_SEMICOLON:   row = 5; col = 2; break;
        case SDL_SCANCODE_APOSTROPHE:  row = 5; col = 3; break;
        case SDL_SCANCODE_MINUS:       row = 5; col = 4; break;
        case SDL_SCANCODE_LEFTBRACKET: row = 5; col = 5; break;
        case SDL_SCANCODE_SPACE:       row = 5; col = 6; break;
        case SDL_SCANCODE_INSERT:      row = 5; col = 7; break;

        // Row 6: bs, up, dn, lf, rg, tab, esc, ret
        case SDL_SCANCODE_BACKSPACE: row = 6; col = 0; break;
        case SDL_SCANCODE_UP:        row = 6; col = 1; break;
        case SDL_SCANCODE_DOWN:      row = 6; col = 2; break;
        case SDL_SCANCODE_LEFT:      row = 6; col = 3; break;
        case SDL_SCANCODE_RIGHT:     row = 6; col = 4; break;
        case SDL_SCANCODE_TAB:       row = 6; col = 5; break;
        case SDL_SCANCODE_ESCAPE:    row = 6; col = 6; break;
        case SDL_SCANCODE_RETURN:    row = 6; col = 7; break;

        // Row 7: f1, f2, f3, f4, f5, _, _, stop
        case SDL_SCANCODE_F1:    row = 7; col = 0; break;
        case SDL_SCANCODE_F2:    row = 7; col = 1; break;
        case SDL_SCANCODE_F3:    row = 7; col = 2; break;
        case SDL_SCANCODE_F4:    row = 7; col = 3; break;
        case SDL_SCANCODE_F5:    row = 7; col = 4; break;
        case SDL_SCANCODE_F6:    row = 7; col = 7; break; // STOP

        // Row 8: shft, ctrl, grph, _, caps, _, _, _
        case SDL_SCANCODE_LSHIFT:
        case SDL_SCANCODE_RSHIFT:    row = 8; col = 0; break;
        case SDL_SCANCODE_LCTRL:
        case SDL_SCANCODE_RCTRL:     row = 8; col = 1; break;
        case SDL_SCANCODE_LALT:
        case SDL_SCANCODE_RALT:      row = 8; col = 2; break;
        case SDL_SCANCODE_CAPSLOCK:  row = 8; col = 4; break;

        default:
            break;
    }

    if (event->type == SDL_EVENT_KEY_DOWN) {
        switch (event->scancode) {
            case SDL_SCANCODE_F7: dbg->input.run_pause = true; break;
            case SDL_SCANCODE_F10: dbg->input.step_over = true; break;
            case SDL_SCANCODE_F11:
                if (event->mod & SDL_KMOD_SHIFT) dbg->input.step_out = true;
                else                             dbg->input.step_into = true;
                break;

            default: break;
        }
    }

    if (row != -1 && col != -1) {
        set_key_state(row, col, (event->type == SDL_EVENT_KEY_DOWN));
    }
}

#define SAMPLE_RATE 22050

static void update_audio(Pc8201 *pc, SDL_AudioStream *stream)
{
    if (pc->audio.sample_count != AUDIO_SAMPLE_BUFFER_SIZE) return;

    size_t byte_count = AUDIO_SAMPLE_BUFFER_SIZE * sizeof(pc->audio.sample_buffer[0]);


    if (!SDL_PutAudioStreamData(stream, pc->audio.sample_buffer, byte_count)) {
        fprintf(stderr, "SDL_PutAudioStreamData: %s\n", SDL_GetError());
    }

    pc->audio.sample_count = 0;
}

uint8_t *read_entire_file(const char *path, size_t *out_size) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return NULL;
    }

    fseek(f, 0, SEEK_END);
    long file_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (file_size < 0) {
        fclose(f);
        return NULL;
    }

    uint8_t *data = (uint8_t *)allocate((size_t)file_size);
    if (data == NULL) {
        fclose(f);
        return NULL;
    }

    size_t bytes_read = fread(data, 1, (size_t)file_size, f);
    fclose(f);

    if (bytes_read != (size_t)file_size) {
        free(data);
        return NULL;
    }

    if (out_size) {
        *out_size = (size_t)file_size;
    }

    return data;
}

static GLuint compile_shader_len(GLenum type, const uint8_t *source, size_t length) {
    if (!source || length == 0) {
        return 0;
    }

    GLuint shader = glCreateShader(type);
    if (!shader) {
        return 0;
    }

    const GLchar *src = (const GLchar *)source;
    GLint len = (GLint)length;
    glShaderSource(shader, 1, &src, &len);
    glCompileShader(shader);

    GLint compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        GLint log_len = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_len);
        if (log_len > 1) {
            static char log[512];
            if (log_len > 511) log_len = 511;
            glGetShaderInfoLog(shader, log_len, NULL, log);
            SDL_Log("Shader compile error: %s", log);
        }
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

static GLuint load_shader_from_file(GLenum type, const char *path) {
    uint8_t *data;
    size_t len;
    if (!(data = read_entire_file(path, &len))) {
        SDL_Log("Failed to read shader file: %s", path);
        return 0;
    }

    GLuint shader = compile_shader_len(type, data, len);
    free(data);

    if (!shader) {
        SDL_Log("Failed to compile shader: %s", path);
    }
    return shader;
}

typedef struct {
    const char *rom_file_path;
    const char *co_file_path;
    const char *dbg_map_path;
} CliOptions;

typedef struct {
    GLuint program;
    GLuint vao;
    GLuint vbo;
    GLuint texture;
    GLint aa_width_loc;
} LcdRenderer;

typedef struct {
    SDL_Window *window;
    SDL_GLContext gl_context;
    SDL_AudioStream *audio_stream;
    LcdRenderer renderer;
    Dbg dbg;
    uint64_t last_time_ns;
    int32_t t_states_excess;
    bool was_paused;
} AppContext;

#define arg_shift(argc, argv) ((argc) > 0 ? (--(argc), *(argv)++) : NULL)

static bool parse_args(int argc, char *argv[], CliOptions *opts) {
    (void)arg_shift(argc, argv); // program name

    *opts = (CliOptions){0};

    while (argc > 0) {
        const char *arg = arg_shift(argc, argv);

        if (strncmp(arg, "--", 2) != 0) {
            continue;
        }

        arg += 2;

        if (strcmp(arg, "rom") == 0) {
            opts->rom_file_path = arg_shift(argc, argv);
            if (!opts->rom_file_path) {
                SDL_Log("Missing argument <ROM File path>.\n");
                return false;
            }
        } else if (strcmp(arg, "co-file") == 0) {
            opts->co_file_path = arg_shift(argc, argv);
            if (!opts->co_file_path) {
                SDL_Log("Missing argument <CO File path>.\n");
                return false;
            }
        } else if (strcmp(arg, "dbg-map") == 0) {
            opts->dbg_map_path = arg_shift(argc, argv);
            if (!opts->dbg_map_path) {
                SDL_Log("Missing argument <Debug map file path>.\n");
                return false;
            }
        } else {
            SDL_Log("Unknown argument: %s\n", arg);
        }
    }

    return true;
}

static bool load_emulator_images(const CliOptions *opts) {
    reset_emulator(CPU_CLOCK_FREQ);

    if (opts->rom_file_path) {
        size_t rom_size = 0;
        uint8_t *rom_data = read_entire_file(opts->rom_file_path, &rom_size);
        if (!rom_data) {
            SDL_Log("Could not open or read ROM file '%s'\n", opts->rom_file_path);
            return false;
        }

        load_rom(rom_data, rom_size);
        free(rom_data);
    }

    if (opts->co_file_path) {
        size_t file_size = 0;
        uint8_t *co_file_data = read_entire_file(opts->co_file_path, &file_size);
        if (!co_file_data) {
            SDL_Log("Could not open or read CO file '%s'\n", opts->co_file_path);
            return false;
        }

        if (file_size <= 6) {
            SDL_Log("Invalid CO file size: %zu bytes\n", file_size);
            free(co_file_data);
            return false;
        }

        load_co_file(co_file_data, (int32_t)file_size, opts->rom_file_path == NULL);
        free(co_file_data);
    }

    return true;
}

static bool init_audio(SDL_AudioStream **out_stream) {
    SDL_AudioSpec spec = {0};
    spec.channels = 1;
    spec.format = SDL_AUDIO_F32;
    spec.freq = SAMPLE_RATE;

    SDL_AudioStream *stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL
    );
    if (!stream) {
        SDL_Log("Couldn't create audio stream: %s", SDL_GetError());
        return false;
    }

    SDL_ResumeAudioStreamDevice(stream);
    *out_stream = stream;
    return true;
}

static bool init_renderer(LcdRenderer *renderer) {
    *renderer = (LcdRenderer){0};


    GLuint vs = load_shader_from_file(GL_VERTEX_SHADER, "assets/shader_lcd.vert");
    if (!vs) return false;

    GLuint fs = load_shader_from_file(GL_FRAGMENT_SHADER, "assets/shader_lcd.frag");
    if (!fs) return false;

    renderer->program = glCreateProgram();
    glAttachShader(renderer->program, vs);
    glAttachShader(renderer->program, fs);
    glLinkProgram(renderer->program);
    glUseProgram(renderer->program);

    float full_screen_quad[] = {
        -1.0f, -1.0f,
         1.0f, -1.0f,
        -1.0f,  1.0f,
         1.0f,  1.0f
    };

    glGenVertexArrays(1, &renderer->vao);
    glGenBuffers(1, &renderer->vbo);

    glBindVertexArray(renderer->vao);
    glBindBuffer(GL_ARRAY_BUFFER, renderer->vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(full_screen_quad), full_screen_quad, GL_STATIC_DRAW);

    GLint pos_attrib = glGetAttribLocation(renderer->program, "a_position");
    glEnableVertexAttribArray(pos_attrib);
    glVertexAttribPointer(pos_attrib, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void *)0);

    glGenTextures(1, &renderer->texture);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, renderer->texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexImage2D(
        GL_TEXTURE_2D, 0, GL_RGBA,
        SCREEN_WIDTH, SCREEN_HEIGHT, 0,
        GL_RGBA, GL_UNSIGNED_BYTE, NULL
    );

    glUniform1i(glGetUniformLocation(renderer->program, "u_image"), 0);
    glUniform2f(
        glGetUniformLocation(renderer->program, "u_resolution"),
        (float)SCREEN_WIDTH + 4,
        (float)SCREEN_HEIGHT + 4
    );

    glUniform3f(glGetUniformLocation(renderer->program, "u_colorBg"),     168.f / 255.f, 172.0f / 255.f, 164.f / 255.f);
    glUniform3f(glGetUniformLocation(renderer->program, "u_colorPixel"),   41.f / 255.f,  42.0f / 255.f,  40.f / 255.f);
    glUniform3f(glGetUniformLocation(renderer->program, "u_colorShadow"), 129.f / 255.f, 130.0f / 255.f, 124.f / 255.f);

    renderer->aa_width_loc = glGetUniformLocation(renderer->program, "u_aaWidth");
    return true;
}

static bool init_app(AppContext *app, const CliOptions *opts) {
    *app = (AppContext){0};

    if (!load_emulator_images(opts)) {
        return false;
    }

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return false;
    }

    if (!init_audio(&app->audio_stream)) {
        return false;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);

    app->window = SDL_CreateWindow(
        "PC8201 Emulator",
        SCREEN_WIDTH * 3,
        SCREEN_HEIGHT * 3,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL
    );
    if (!app->window) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        return false;
    }

    app->gl_context = SDL_GL_CreateContext(app->window);
    if (!app->gl_context) {
        SDL_Log("SDL_GL_CreateContext failed: %s", SDL_GetError());
        return false;
    }

    SDL_GL_SetSwapInterval(1);

    if (!load_gl_extensions()) {
        return false;
    }

    if (opts->dbg_map_path) {
        dbg_init(&app->dbg, &g_pc, opts->dbg_map_path);
    }

    if (!init_renderer(&app->renderer)) {
        return false;
    }

    app->last_time_ns = SDL_GetTicksNS();
    app->was_paused = app->dbg.paused;
    return true;
}

static void cleanup_renderer(LcdRenderer *renderer) {
    if (renderer->texture) {
        glDeleteTextures(1, &renderer->texture);
        renderer->texture = 0;
    }
    if (renderer->vbo) {
        glDeleteBuffers(1, &renderer->vbo);
        renderer->vbo = 0;
    }
    if (renderer->vao) {
        glDeleteVertexArrays(1, &renderer->vao);
        renderer->vao = 0;
    }
    if (renderer->program) {
        glDeleteProgram(renderer->program);
        renderer->program = 0;
    }
}

static void cleanup_app(AppContext *app) {
    cleanup_renderer(&app->renderer);
    dbg_free(&app->dbg);

    if (app->audio_stream) {
        SDL_DestroyAudioStream(app->audio_stream);
        app->audio_stream = NULL;
    }
    if (app->gl_context) {
        SDL_GL_DestroyContext(app->gl_context);
        app->gl_context = NULL;
    }
    if (app->window) {
        SDL_DestroyWindow(app->window);
        app->window = NULL;
    }
    if (SDL_WasInit(0) != 0) {
        SDL_Quit();
    }
}

static bool process_events(AppContext *app, const Layout *layout, int window_w, int window_h) {
    (void)window_w;
    app->dbg.input = (DbgInput){0};

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            return false;
        } else if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
            if (!event.key.repeat) {
                if (event.key.key == SDLK_F12 && event.type == SDL_EVENT_KEY_DOWN) {
                    app->dbg.debugger_enabled = !app->dbg.debugger_enabled;
                } else {
                    handle_sdl_key(&event.key, &app->dbg);
                }
            }
        } else if (app->dbg.debugger_enabled && layout->code_rect.h > 0) {
            float code_top_y = (float)(window_h - (layout->code_rect.y + layout->code_rect.h));
            FloatRect area = { layout->code_rect.x, code_top_y, layout->code_rect.w, layout->code_rect.h };
            dbg_handle_event(&app->dbg, &event, area);
        }
    }

    return true;
}

static void step_simulation(AppContext *app) {
    if (app->dbg.input.run_pause) {
        app->dbg.paused = !app->dbg.paused;
    }

    if (app->dbg.paused) {
        if (app->dbg.input.step_into) {
            step_into();
            dbg_scroll_to_pc(&app->dbg);
        } else if (app->dbg.input.step_over) {
            step_over();
            dbg_scroll_to_pc(&app->dbg);
        } else if (app->dbg.input.step_out) {
            set_step_out_breakpoint();
            app->dbg.paused = false;
        }
        app->was_paused = true;
        return;
    }

    uint64_t current_time = SDL_GetTicksNS();
    if (app->was_paused) {
        app->last_time_ns = current_time;
        app->was_paused = false;
    }

    double delta_time = (double)(current_time - app->last_time_ns) / 1e9;
    if (delta_time > 0.1) {
        delta_time = 0.1;
    }
    app->last_time_ns = current_time;

    int32_t t_state_goal = (int32_t)(CPU_CLOCK_FREQ * delta_time) - app->t_states_excess;
    if (t_state_goal > 0) {
        app->t_states_excess = run(t_state_goal);
        if (app->t_states_excess < 0) {
            app->t_states_excess = 0;
            app->dbg.paused = true;
            app->was_paused = true;
            dbg_scroll_to_pc(&app->dbg);
        }
    }
}

static void set_scissor_rect(IntRect r) {
    if (r.w < 0) r.w = 0;
    if (r.h < 0) r.h = 0;
    glScissor(r.x, r.y, r.w, r.h);
}

static IntRect rect_clamp_nonneg(IntRect r) {
    if (r.w < 0) r.w = 0;
    if (r.h < 0) r.h = 0;
    return r;
}

static void rect_split_h(IntRect r, int left_w, int gap, IntRect *out_left, IntRect *out_right) {
    r = rect_clamp_nonneg(r);
    if (left_w < 0) left_w = 0;
    if (left_w > r.w) left_w = r.w;
    if (gap < 0) gap = 0;

    int right_start = left_w + gap;
    int right_w = (right_start < r.w) ? (r.w - right_start) : 0;

    if (out_left)  *out_left  = (IntRect){ r.x, r.y, left_w, r.h };
    if (out_right) *out_right = (IntRect){ r.x + right_start, r.y, right_w, r.h };
}

/* Splits r vertically in GL coords (y = 0 at bottom), placing top_h at the top */
static void rect_split_v_top(IntRect r, int top_h, int gap, IntRect *out_top, IntRect *out_bottom) {
    r = rect_clamp_nonneg(r);
    if (top_h < 0) top_h = 0;
    if (top_h > r.h) top_h = r.h;
    if (gap < 0) gap = 0;

    int bottom_h = r.h - top_h - gap;
    if (bottom_h < 0) bottom_h = 0;

    int top_y = r.y + (r.h - top_h);

    if (out_top)    *out_top    = (IntRect){ r.x, top_y, r.w, top_h };
    if (out_bottom) *out_bottom = (IntRect){ r.x, r.y, r.w, bottom_h };
}

static IntRect rect_fit_aspect(IntRect bounds, int content_w, int content_h, bool center_x, bool center_y) {
    bounds = rect_clamp_nonneg(bounds);
    if (bounds.w <= 0 || bounds.h <= 0 || content_w <= 0 || content_h <= 0) {
        return (IntRect){ bounds.x, bounds.y, 0, 0 };
    }

    float scale_w = (float)bounds.w / (float)content_w;
    float scale_h = (float)bounds.h / (float)content_h;
    float scale = (scale_w < scale_h) ? scale_w : scale_h;

    int w = (int)((float)content_w * scale);
    int h = (int)((float)content_h * scale);
    if (w < 1) w = 1;
    if (h < 1) h = 1;

    int x = center_x ? (bounds.x + (bounds.w - w) / 2) : bounds.x;
    int y = center_y ? (bounds.y + (bounds.h - h) / 2) : bounds.y;
    return (IntRect){ x, y, w, h };
}

static IntRect rect_inset(IntRect r, int pad_x, int pad_y) {
    if (pad_x < 0) pad_x = 0;
    if (pad_y < 0) pad_y = 0;

    int w = r.w - pad_x * 2;
    int h = r.h - pad_y * 2;
    if (w < 0) w = 0;
    if (h < 0) h = 0;

    return (IntRect){
        .x = r.x + pad_x,
        .y = r.y + pad_y,
        .w = w,
        .h = h,
    };
}

static IntRect rect_pad(IntRect r, int pad) {
    return rect_inset(r, pad, pad);
}

static Layout compute_layout(bool debugger_enabled, int window_w, int window_h) {
    if (window_w < 1) window_w = 1;
    if (window_h < 1) window_h = 1;

    Layout layout = {0};
    const int outer_pad = 6;
    const int gap = 6;
    const int panel_pad = 4;

    IntRect root = rect_pad((IntRect){ 0, 0, window_w, window_h }, outer_pad);

    if (!debugger_enabled) {
        layout.lcd_rect = rect_fit_aspect(root, SCREEN_WIDTH, SCREEN_HEIGHT, true, true);
        return layout;
    }

    IntRect left_col, right_col;
    rect_split_h(root, (root.w * 2) / 3, gap, &left_col, &right_col);

    int top_band_h = root.h / 4;
    if (top_band_h < SCREEN_HEIGHT) {
        top_band_h = (SCREEN_HEIGHT < root.h) ? SCREEN_HEIGHT : root.h;
    }

    IntRect lcd_band, code_band;
    rect_split_v_top(left_col, top_band_h, gap, &lcd_band, &code_band);

    int reg_h = (int)((float)root.h * 0.38f);
    IntRect reg_band, mem_band;
    rect_split_v_top(right_col, reg_h, gap, &reg_band, &mem_band);

    layout.lcd_rect  = rect_fit_aspect(rect_pad(lcd_band, panel_pad), SCREEN_WIDTH, SCREEN_HEIGHT, true, true);
    layout.code_rect = rect_pad(code_band, panel_pad);
    layout.reg_rect  = rect_pad(reg_band, panel_pad);
    layout.mem_rect  = rect_pad(mem_band, panel_pad);

    return layout;
}
static void render_frame(AppContext *app, const Layout *layout, int window_w, int window_h) {
    /* Clear the entire window once before restricting draws with scissor rects */
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, window_w, window_h);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glEnable(GL_SCISSOR_TEST);

    if (layout->lcd_rect.w > 0 && layout->lcd_rect.h > 0) {
        float lcd_scale = (float)layout->lcd_rect.w / (float)SCREEN_WIDTH;
        if (lcd_scale <= 0.0f) {
            lcd_scale = 1.0f;
        }

        glViewport(layout->lcd_rect.x, layout->lcd_rect.y, layout->lcd_rect.w, layout->lcd_rect.h);
        set_scissor_rect(layout->lcd_rect);

        glUseProgram(app->renderer.program);
        if (app->renderer.aa_width_loc >= 0) {
            glUniform2f(app->renderer.aa_width_loc, 1.0f / lcd_scale, 1.0f / lcd_scale);
        }

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, app->renderer.texture);
        glTexSubImage2D(
            GL_TEXTURE_2D, 0, 0, 0,
            SCREEN_WIDTH, SCREEN_HEIGHT,
            GL_RGBA, GL_UNSIGNED_BYTE,
            get_canvas_buffer()
        );

        glBindVertexArray(app->renderer.vao);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    }

    if (app->dbg.debugger_enabled) {
        if (layout->code_rect.w > 0 && layout->code_rect.h > 0) {
            glViewport(layout->code_rect.x, layout->code_rect.y, layout->code_rect.w, layout->code_rect.h);
            set_scissor_rect(layout->code_rect);

            /* Dark gray background for the code viewer */
            glClearColor(0.12f, 0.12f, 0.13f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            dbg_draw_source(&app->dbg, (float)layout->code_rect.w, (float)layout->code_rect.h);
        }

        if (layout->reg_rect.w > 0 && layout->reg_rect.h > 0) {
            glViewport(layout->reg_rect.x, layout->reg_rect.y, layout->reg_rect.w, layout->reg_rect.h);
            set_scissor_rect(layout->reg_rect);
            dbg_draw_registers(&app->dbg, (float)layout->reg_rect.w, (float)layout->reg_rect.h);
        }
    }

    glDisable(GL_SCISSOR_TEST);
    SDL_GL_SwapWindow(app->window);
}

static bool run_frame(AppContext *app) {
    int window_w = 0;
    int window_h = 0;
    SDL_GetWindowSizeInPixels(app->window, &window_w, &window_h);

    Layout layout = compute_layout(app->dbg.debugger_enabled, window_w, window_h);

    if (!process_events(app, &layout, window_w, window_h)) return false;
    step_simulation(app);
    update_audio(&g_pc, app->audio_stream);
    render_frame(app, &layout, window_w, window_h);
    return true;
}

int main(int argc, char *argv[]) {
    int exit_code = 1;
    CliOptions opts;
    if (!parse_args(argc, argv, &opts)) {
        return 1;
    }

    AppContext app;
    if (!init_app(&app, &opts)) {
        goto cleanup;
    }

    while (run_frame(&app));

    exit_code = 0;

cleanup:
    cleanup_app(&app);
    return exit_code;
}

#endif // TARGET_DESKTOP
