#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <glob.h>
#include <grp.h>
#include <limits.h>
#ifdef __GLIBC__
#include <malloc.h>
#endif
#include <poll.h>
#include <pthread.h>
#include <pwd.h>
#include <regex.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define ES_NAME "es"
#define ES_FULL_NAME "easy shell"

#define ES_CONFIG_SUBDIR "/.config/es"
#define ES_CONFIG_FILE "/.config/es/config.es"
#define ES_CACHE_SUBDIR "/.cache/es"
#define ES_HISTORY_FILE "/.cache/es/history"
#define ES_DIRS_FILE "/.cache/es/dirs"
#define ES_LOCALE_FILE "/etc/locale.conf"
#define ES_FALLBACK_LOCALE "C.UTF-8"

#define ES_MAX_LINE 4096
#define ES_MAX_CMD 8192
#define ES_MAX_TOKENS 256
#define ES_MAX_ARGS 128
#define ES_MAX_CMDS 32
#define ES_MAX_HISTORY 1024
#define ES_MAX_ALIASES 256
#define ES_MAX_VARS 256
#define ES_MAX_FUNCS 128
#define ES_MAX_JOBS 64
#define ES_MAX_DIRS 512
#define ES_MAX_PATH 4096
#define ES_MAX_NAME 128
#define ES_MAX_DEPTH 32
#define ES_MAX_SUGGEST 256
#define ES_MAX_MATCHES 128
#define ES_MAX_MENU_ROWS 8
#define ES_READ_BUF 4096

#define ES_DEFAULT_PROMPT "{user:red} {dir:blue} {sym} "
#define ES_DEFAULT_RPROMPT "{git:yellow}"
#define ES_PROMPT_SYM "❯"
#define ES_PROMPT_SYM_ERR "❯"
#define ES_DEFAULT_TERM_COLS 80
#define ES_ENABLE_HIGHLIGHT 1
#define ES_ENABLE_AUTOSUGGEST 1
#define ES_ENABLE_LS_ICONS 1
#define ES_ENABLE_AUTO_LS 0
#define ES_ENABLE_BRACKETED_PASTE 1
#define ES_HIST_SAVE_ON_EXIT 1
#define ES_PROBE_CACHE_SIZE 64
#define ES_PROBE_WORKERS 2
#define ES_PROBE_STACK_SIZE (64 * 1024)
#define ES_CONFIG_POLL_MS 500

#define ES_COL_RESET "\x1b[0m"
#define ES_COL_BOLD "\x1b[1m"
#define ES_COL_UNDERLINE "\x1b[4m"
#define ES_COL_NO_UNDERLINE "\x1b[24m"
#define ES_COL_REVERSE "\x1b[7m"
#define ES_COL_RED "\x1b[31m"
#define ES_COL_GREEN "\x1b[32m"
#define ES_COL_YELLOW "\x1b[33m"
#define ES_COL_BLUE "\x1b[34m"
#define ES_COL_MAGENTA "\x1b[35m"
#define ES_COL_CYAN "\x1b[36m"
#define ES_COL_CMD_OK "\x1b[97m"
#define ES_COL_CMD_BAD "\x1b[91m"
#define ES_COL_CMD_PARTIAL "\x1b[93m"
#define ES_COL_BUILTIN "\x1b[97m"
#define ES_COL_ALIAS "\x1b[97m"
#define ES_COL_STRING "\x1b[93m"
#define ES_COL_VAR "\x1b[95m"
#define ES_COL_OP "\x1b[94m"
#define ES_COL_FLAG "\x1b[96m"
#define ES_COL_NUM "\x1b[95m"
#define ES_COL_PATH_DIR "\x1b[91;4m"
#define ES_COL_PATH_FILE "\x1b[92;4m"
#define ES_COL_PATH_PARTIAL "\x1b[93m"
#define ES_COL_PATH_BAD "\x1b[91m"
#define ES_COL_COMMENT "\x1b[90m"
#define ES_COL_SUGGEST "\x1b[90m"
#define ES_COL_PROMPT_USER "\x1b[91m"
#define ES_COL_PROMPT_DIR "\x1b[94m"
#define ES_COL_PROMPT_OK "\x1b[93m"
#define ES_COL_PROMPT_ERR "\x1b[91m"
#define ES_COL_RPROMPT "\x1b[93m"
#define ES_COL_TAB_ITEM "\x1b[38;5;246m"
#define ES_COL_TAB_DIR "\x1b[38;5;110m"
#define ES_COL_TAB_SEL "\x1b[48;5;238;97;1m"

#define ES_ICO_DIR ""
#define ES_ICO_FILE ""
#define ES_ICO_PIPE "󰈲"
#define ES_ICO_SOCK "󰆨"
#define ES_ICO_EXEC ""
#define ES_ICO_LINK_DIR ""
#define ES_ICO_LINK_FILE ""
#define ES_ICO_DEV_CHAR ""
#define ES_ICO_DEV_BLOCK "󰜫"

#define ES_KEY_CTRL_A 1
#define ES_KEY_CTRL_B 2
#define ES_KEY_CTRL_C 3
#define ES_KEY_CTRL_D 4
#define ES_KEY_CTRL_E 5
#define ES_KEY_CTRL_F 6
#define ES_KEY_CTRL_H 8
#define ES_KEY_TAB 9
#define ES_KEY_ENTER_LF 10
#define ES_KEY_CTRL_K 11
#define ES_KEY_CTRL_L 12
#define ES_KEY_ENTER_CR 13
#define ES_KEY_CTRL_N 14
#define ES_KEY_CTRL_P 16
#define ES_KEY_CTRL_R 18
#define ES_KEY_CTRL_U 21
#define ES_KEY_CTRL_V 22
#define ES_KEY_CTRL_W 23
#define ES_KEY_ESC 27
#define ES_KEY_BACKSPACE 127

#define ES_KEY_ARROW_UP 1001
#define ES_KEY_ARROW_DOWN 1002
#define ES_KEY_ARROW_RIGHT 1003
#define ES_KEY_ARROW_LEFT 1004
#define ES_KEY_HOME 1005
#define ES_KEY_END 1006
#define ES_KEY_DELETE 1007
#define ES_KEY_PASTE_START 1008
#define ES_KEY_PASTE_END 1009
#define ES_KEY_SHIFT_TAB 1010
#define ES_MAX_TAB_ROWS 6
#define ES_MAX_BINDS 32
#define ES_MAX_WATCHED 32
#define ES_KEY_ALT_BASE 2000
#define ES_KEY_CTRL_LEFT 1011
#define ES_KEY_CTRL_RIGHT 1012
#define ES_KEY_CTRL_BACKSPACE 1013
#define ES_MOD_SHIFT 1
#define ES_MOD_ALT 2
#define ES_MOD_CTRL 4
#define ES_KEY_COMBO_BASE 0x10000
#define ES_KEY_COMBO(m, b) (ES_KEY_COMBO_BASE | (((m) & 7) << 12) | ((b) & 0xFFF))

#define ES_TOK_WORD 0
#define ES_TOK_PIPE 1
#define ES_TOK_AND 2
#define ES_TOK_OR 3
#define ES_TOK_SEMI 4
#define ES_TOK_BG 5
#define ES_TOK_REDIR_IN 6
#define ES_TOK_REDIR_OUT 7
#define ES_TOK_REDIR_APP 8
#define ES_TOK_REDIR_ERR 9
#define ES_TOK_REDIR_ERR2OUT 10

#define ES_EXIT_OK 0
#define ES_EXIT_FAIL 1
#define ES_EXIT_SYNTAX 2
#define ES_EXIT_NOT_EXEC 126
#define ES_EXIT_NOT_FOUND 127

#define ES_CLIP_WL "wl-paste -n 2>/dev/null"
#define ES_CLIP_XCLIP "xclip -o -selection clipboard 2>/dev/null"
#define ES_CLIP_XSEL "xsel -ob 2>/dev/null"
#define ES_CLIP_PB "pbpaste 2>/dev/null"

typedef struct {
    char *name;
    char *value;
} es_pair;

typedef struct {
    int key;
    char *spec;
    char *cmd;
} es_bind;

typedef struct {
    char *name;
    char *body;
} es_func;

typedef struct {
    pid_t pid;
    int id;
    int active;
    char *cmd;
} es_job;

typedef struct {
    char *path;
    int score;
    long last_ts;
} es_dir_entry;

typedef struct {
    int type;
    char *text;
} es_token;

typedef struct {
    char *argv[ES_MAX_ARGS];
    int argc;
    char *in_file;
    char *out_file;
    int out_append;
    char *err_file;
    int err_to_out;
} es_cmd;

typedef struct {
    const char *key;
    const char *icon;
} es_icon_map;

typedef struct {
    int last_status;
    int should_exit;
    int exit_code;
    int interactive;
    int depth;
    int history_count;
    int alias_count;
    int var_count;
    int func_count;
    int dir_count;
    int next_job_id;
    char *history[ES_MAX_HISTORY];
    char *hist_cwd[ES_MAX_HISTORY];
    long hist_ts[ES_MAX_HISTORY];
    time_t hist_mtime;
    long hist_mtime_nsec;
    off_t hist_size;
    es_pair aliases[ES_MAX_ALIASES];
    es_pair vars[ES_MAX_VARS];
    es_func funcs[ES_MAX_FUNCS];
    es_job jobs[ES_MAX_JOBS];
    es_dir_entry dirs[ES_MAX_DIRS];
    char *config_path;
    char *cache_path;
    char *history_path;
    char *dirs_path;
    char prompt_fmt[ES_MAX_SUGGEST];
    char rprompt_fmt[ES_MAX_SUGGEST];
    int highlight_enabled;
    int autosuggest_enabled;
    int ls_icons_enabled;
    int auto_ls_enabled;
    time_t config_mtime;
    long config_mtime_nsec;
    off_t config_size;
    int reloading_config;
    int bind_count;
    es_bind binds[ES_MAX_BINDS];
    int returning;
    int return_code;
    char *script_dir;
    char *render_out;
    size_t render_out_cap;
    char *render_hl;
    size_t render_hl_cap;
    int tracking_config;
    int watched_count;
    struct { char *path; time_t mtime; long mtime_nsec; off_t size; } watched[ES_MAX_WATCHED];
} es_state;

extern char **environ;

static es_state g_es;
static struct termios orig_termios;
static int raw_active = 0;

static const char *const k_builtins[] = {
    "cd", "z", "ls", "pwd", "exit", "echo", "set", "export", "unset", "env",
    "alias", "unalias", "source", ".", "include", "history", "clear", "type",
    "which", "read", "check", "has", "exists", "is_interactive", "test", "[", "printf", "command",
    "true", "false", ":", "ulimit", "umask", "eval", "exec", "wait", "kill", "builtin", "hash", "pushd", "popd", "dirs", "shift", "jobs", "fg", "bg", "disown", "set_color", "functions", "abbr", "commandline", "count", "return", "bind", "zoxide", "__zoxide_z", "fish_git_prompt", "prompt_pwd", "open", "get", "rg", "fd", "tre", "help", NULL
};

static const es_icon_map k_lsd_names[] = {
    { "a.out", "" }, { ".asoundrc", "" }, { ".atom", "" }, { ".ash", "" },
    { ".ash_history", "" }, { "authorized_keys", "" }, { "assets", "" },
    { ".android", "" }, { ".audacity", "" }, { "backups", "󰁯" },
    { ".bash_history", "󱆃" }, { ".bash_logout", "󱆃" }, { ".bash_profile", "󱆃" },
    { ".bashrc", "󱆃" }, { "bin", "" }, { ".bpython_history", "" },
    { "build", "" }, { "bspwmrc", "" }, { ".cache", "󰃨" }, { "cache", "󰃨" },
    { "cargo", "" }, { ".cargo", "" }, { "changelog", "" },
    { ".clang-format", "" }, { "cmakelists.txt", "" }, { "config", "" },
    { ".config", "" }, { "configure", "" }, { "containerfile", "" },
    { "contributing", "" }, { "copyright", "" }, { "crontab", "" },
    { "crypttab", "" }, { ".cshrc", "󱆃" }, { ".dbus", "" }, { "desktop", "" },
    { "docker", "" }, { "dockerfile", "" }, { "doc", "" }, { "dist", "" },
    { "documents", "" }, { ".doom", "" }, { "downloads", "󰉍" },
    { ".ds_store", "" }, { ".editorconfig", "" }, { ".electron", "" },
    { ".emacs", "" }, { ".env", "" }, { "environment", "" }, { "etc", "" },
    { "favicon", "" }, { "fstab", "" }, { ".gitattributes", "" },
    { ".gitconfig", "" }, { ".gitcredentials", "" }, { ".github", "" },
    { ".gitignore", "" }, { ".gitlab", "" }, { ".gitmodules", "" },
    { ".git", "" }, { ".gnupg", "󰢬" }, { "gradle", "" }, { "gradlew", "" },
    { "group", "" }, { "gruntfile", "" }, { "gshadow", "" },
    { "gulpfile", "" }, { "home", "" }, { "hostname", "" }, { "hosts", "󰀂" },
    { ".htaccess", "" }, { "htoprc", "" }, { ".htpasswd", "" },
    { ".icons", "" }, { "icons", "" }, { "id_dsa", "󰷖" }, { "id_ecdsa", "󰷖" },
    { "id_rsa", "󰷖" }, { "img", "" }, { "include", "" }, { ".inputrc", "" },
    { "inputrc", "" }, { "jenkinsfile", "" }, { ".jupyter", "" },
    { "kbuild", "" }, { "kconfig", "" }, { "known_hosts", "" },
    { ".kshrc", "" }, { "libexec", "" }, { "lib32", "" }, { "lib64", "" },
    { "lib", "" }, { "license", "" }, { "licenses", "" }, { "mail", "󰇰" },
    { "maintainers", "" }, { "makefile", "" }, { "gnumakefile", "" },
    { "manifest", "" }, { "md5sum", "󰕥" }, { "meson", "" },
    { "meson.build", "" }, { "media", "" }, { "music", "󱍙" },
    { "muttrc", "" }, { ".muttrc", "" }, { ".mypy_cache", "󰃨" },
    { "neomuttrc", "" }, { "node_modules", "" }, { ".node_repl_history", "" },
    { "npmignore", "" }, { ".npm", "" }, { "nvim", "" }, { "obj", "" },
    { "package.json", "" }, { "package-lock.json", "" }, { "passwd", "" },
    { "pictures", "󰉏" }, { "pkgbuild", "" }, { ".pki", "" },
    { "profile", "" }, { ".profile", "" }, { "public", "" },
    { "__pycache__", "" }, { "pyproject.toml", "" }, { ".python_history", "" },
    { ".pypirc", "" }, { "readme", "" }, { "readme.md", "" },
    { "requirements.txt", "󰌠" }, { "robots.txt", "󰚩" }, { "root", "󰉐" },
    { ".rustup", "" }, { "rustfmt.toml", "" }, { "sbin", "" },
    { "scripts", "" }, { "sha256sum", "󰕥" }, { "shadow", "" },
    { "share", "" }, { ".shellcheckrc", "" }, { "shells", "" },
    { ".sqlite_history", "" }, { "src", "󱧼" }, { "source", "󱧼" },
    { ".ssh", "󰢬" }, { "static", "" }, { "sudoers", "" }, { "sxhkdrc", "" },
    { "tests", "󰙨" }, { "test", "󰙨" }, { "tigrc", "" }, { "timezone", "" },
    { ".trash", "" }, { "unlicense", "" }, { "vagrantfile", "" },
    { "vendor", "󰫦" }, { "venv", "󰌠" }, { "videos", "" },
    { ".viminfo", "" }, { ".vimrc", "" }, { "vimrc", "" }, { ".vim", "" },
    { "vim", "" }, { ".vscode", "" }, { "webpack", "󰜫" }, { ".wgetrc", "" },
    { "wgetrc", "" }, { ".xauthority", "" }, { ".xinitrc", "" },
    { ".xmodmap", "" }, { ".xprofile", "" }, { ".xresources", "" },
    { ".yarnrc", "" }, { "yarn.lock", "" }, { "zathurarc", "" },
    { ".zlogin", "󱆃" }, { ".zlogout", "󱆃" }, { ".zprofile", "󱆃" },
    { ".zsh_history", "󱆃" }, { ".zshrc", "󱆃" }, { NULL, NULL }
};

static const es_icon_map k_lsd_exts[] = {
    { "1", "" }, { "2", "" }, { "3", "" }, { "4", "" }, { "5", "" },
    { "6", "" }, { "7", "" }, { "8", "" }, { "7z", "" }, { "a", "" },
    { "ai", "" }, { "ape", "" }, { "apk", "" }, { "apng", "" },
    { "ar", "" }, { "asc", "󰦝" }, { "asm", "" }, { "asp", "" },
    { "avi", "" }, { "avif", "" }, { "avro", "" }, { "awk", "" },
    { "bak", "󰁯" }, { "bash", "" }, { "bat", "" }, { "bin", "" },
    { "bmp", "" }, { "bz2", "" }, { "c", "" }, { "cc", "" },
    { "cfg", "" }, { "cjs", "" }, { "class", "" }, { "clj", "" },
    { "cljs", "" }, { "cls", "" }, { "cmd", "" }, { "coffee", "" },
    { "conf", "" }, { "cp", "" }, { "cpp", "" }, { "cs", "󰌛" },
    { "csh", "" }, { "cshtml", "" }, { "csproj", "󰌛" }, { "css", "" },
    { "csv", "" }, { "csx", "󰌛" }, { "cts", "" }, { "cue", "" },
    { "cxx", "" }, { "cypher", "" }, { "dart", "" }, { "dat", "" },
    { "db", "" }, { "deb", "" }, { "desktop", "" }, { "diff", "" },
    { "dll", "" }, { "doc", "" }, { "docx", "" }, { "dump", "" },
    { "ebook", "" }, { "ebuild", "" }, { "eclass", "" }, { "egg", "" },
    { "ejs", "" }, { "el", "󰅲" }, { "elf", "" }, { "elm", "" },
    { "env", "" }, { "eot", "" }, { "epub", "" }, { "erb", "" },
    { "erl", "" }, { "es", "" }, { "ex", "" }, { "exe", "" },
    { "exs", "" }, { "fish", "" }, { "flac", "" }, { "flv", "" },
    { "fnl", "" }, { "font", "" }, { "fs", "" }, { "fsi", "" },
    { "fsx", "" }, { "gif", "" }, { "git", "" }, { "go", "" },
    { "gpg", "󰦝" }, { "gradle", "" }, { "gz", "" }, { "h", "" },
    { "hbs", "" }, { "heic", "" }, { "heif", "" }, { "hh", "" },
    { "hpp", "" }, { "hs", "" }, { "htm", "" }, { "html", "" },
    { "hxx", "" }, { "ico", "" }, { "img", "" }, { "in", "" },
    { "ini", "" }, { "ipynb", "" }, { "iso", "" }, { "jar", "" },
    { "java", "" }, { "jl", "" }, { "jpeg", "" }, { "jpg", "" },
    { "js", "" }, { "json", "" }, { "jsonc", "" }, { "jsx", "" },
    { "key", "󰌆" }, { "ksh", "" }, { "kt", "" }, { "kts", "" },
    { "ld", "" }, { "less", "" }, { "lhs", "" }, { "lisp", "󰅲" },
    { "lock", "" }, { "log", "" }, { "lss", "" }, { "lua", "" },
    { "lz", "" }, { "m4", "" }, { "m4a", "" }, { "m4v", "" },
    { "make", "" }, { "makefile", "" }, { "man", "" }, { "markdown", "" },
    { "md", "" }, { "mjs", "" }, { "mk", "" }, { "mkd", "" },
    { "mkv", "" }, { "ml", "" }, { "mli", "" }, { "mobi", "" },
    { "mov", "" }, { "mp3", "" }, { "mp4", "" }, { "msi", "" },
    { "mts", "" }, { "nim", "" }, { "nix", "" }, { "o", "" },
    { "odp", "" }, { "ods", "" }, { "odt", "" }, { "ogg", "" },
    { "ogv", "" }, { "old", "󰁯" }, { "opus", "" }, { "org", "" },
    { "orig", "󰁯" }, { "otf", "" }, { "patch", "" }, { "pdf", "" },
    { "pem", "󰌆" }, { "phar", "" }, { "php", "" }, { "pkg", "" },
    { "pl", "" }, { "plist", "" }, { "pm", "" }, { "png", "" },
    { "pp", "" }, { "ppt", "" }, { "pptx", "" }, { "properties", "" },
    { "ps1", "" }, { "psd", "" }, { "pub", "󰌆" }, { "pug", "" },
    { "py", "" }, { "pyc", "" }, { "r", "󰟔" }, { "rar", "" },
    { "rb", "" }, { "rdoc", "" }, { "rlib", "" }, { "rmd", "" },
    { "rmeta", "" }, { "rpm", "" }, { "rs", "" }, { "rtf", "" },
    { "ru", "" }, { "s", "" }, { "sass", "" }, { "scala", "" },
    { "scss", "" }, { "sh", "" }, { "shell", "" }, { "sig", "" },
    { "so", "" }, { "sql", "" }, { "sqlite3", "" }, { "srt", "󰨖" },
    { "styl", "" }, { "sub", "󰨖" }, { "svelte", "" }, { "svg", "" },
    { "swift", "" }, { "swp", "" }, { "sym", "" }, { "tar", "" },
    { "taz", "" }, { "tbz", "" }, { "tbz2", "" }, { "tex", "" },
    { "tgz", "" }, { "tiff", "" }, { "toml", "" }, { "ts", "" },
    { "tsx", "" }, { "ttc", "" }, { "ttf", "" }, { "twig", "" },
    { "txt", "" }, { "vim", "" }, { "vtt", "󰅞" }, { "vue", "󰡄" },
    { "wav", "" }, { "webm", "" }, { "webp", "" }, { "whl", "" },
    { "wma", "" }, { "wmv", "" }, { "woff", "" }, { "woff2", "" },
    { "xbps", "" }, { "xcf", "" }, { "xls", "" }, { "xlsx", "" },
    { "xml", "" }, { "xz", "" }, { "yaml", "" }, { "yml", "" },
    { "zig", "" }, { "zip", "" }, { "zon", "" }, { "zsh", "" },
    { "zst", "" }, { NULL, NULL }
};

static int es_exec_line(const char *line);
static long long es_arith_eval(const char *expr);
static char *join_args(int argc, char **argv, int start);
static int es_exec_script(const char *path);
static int es_is_builtin(const char *cmd);
static int is_keyword_word(const char *word);
static int is_operator_char(char c);
static int es_run_builtin(int argc, char **argv);
static int es_bash_is_ident_start(char c);
static int es_bash_is_ident_char(char c);
static int run_function(const char *body, int argc, char **argv);
static int es_exec_line(const char *line);
static void es_build_prompt(char *out, size_t out_sz);
static void es_build_rprompt(char *out, size_t out_sz);
static int es_run_ls(int argc, char **argv);
static int cd_to(const char *target);
static void es_maybe_auto_ls(void);
static int es_cp_width(unsigned int cp);
static unsigned int es_utf8_cp_at(const char *s, size_t max_len, size_t *step);
static int es_smart_prefix(const char *str, const char *prefix, size_t plen);
static int ci_contains(const char *hay, const char *needle);
static int es_match_rank(const char *hay, const char *needle, size_t nlen);
static size_t es_utf8_fit_cols(const char *s, size_t slen, int max_cols, int *out_cols);
static int term_cols(void);

static void ensure_dir(const char *path) {
    mkdir(path, 0755);
}

static void ensure_dirs(void) {
    const char *home = getenv("HOME");
    if (!home || !*home) {
        return;
    }
    char dir[ES_MAX_PATH];
    snprintf(dir, sizeof(dir), "%s/.config", home);
    ensure_dir(dir);
    snprintf(dir, sizeof(dir), "%s%s", home, ES_CONFIG_SUBDIR);
    ensure_dir(dir);
    snprintf(dir, sizeof(dir), "%s/.cache", home);
    ensure_dir(dir);
    snprintf(dir, sizeof(dir), "%s%s", home, ES_CACHE_SUBDIR);
    ensure_dir(dir);
}

static void es_load_locale_file(const char *path) {
    FILE *fp = fopen(path, "r");
    if (!fp) {
        return;
    }
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        char *s = line;
        while (*s == ' ' || *s == '\t') s++;
        if (*s == '#' || *s == '\n' || *s == '\r' || *s == '\0') continue;
        char *eq = strchr(s, '=');
        if (!eq) continue;
        *eq = '\0';
        char *key = s;
        char *kend = eq;
        while (kend > key && (kend[-1] == ' ' || kend[-1] == '\t')) kend--;
        *kend = '\0';
        if (strcmp(key, "LANG") != 0 && strncmp(key, "LC_", 3) != 0) continue;
        char *val = eq + 1;
        while (*val == ' ' || *val == '\t') val++;
        size_t vlen = strlen(val);
        while (vlen > 0 && (val[vlen - 1] == '\n' || val[vlen - 1] == '\r' || val[vlen - 1] == ' ' || val[vlen - 1] == '\t')) {
            val[--vlen] = '\0';
        }
        if (vlen >= 2 && ((val[0] == '"' && val[vlen - 1] == '"') || (val[0] == '\'' && val[vlen - 1] == '\''))) {
            val[vlen - 1] = '\0';
            val++;
        }
        if (*val) {
            const char *cur = getenv(key);
            if (!cur || !*cur) {
                setenv(key, val, 1);
            }
        }
    }
    fclose(fp);
}

static void es_init_locale(void) {
    const char *lang = getenv("LANG");
    const char *lc_all = getenv("LC_ALL");
    const char *lc_ctype = getenv("LC_CTYPE");
    if ((!lang || !*lang) && (!lc_all || !*lc_all)) {
        es_load_locale_file(ES_LOCALE_FILE);
        lang = getenv("LANG");
        lc_all = getenv("LC_ALL");
        lc_ctype = getenv("LC_CTYPE");
    }
    if ((!lc_all || !*lc_all) && (!lc_ctype || !*lc_ctype) &&
        (!lang || !*lang || strcmp(lang, "C") == 0 || strcmp(lang, "POSIX") == 0)) {
        setenv("LANG", ES_FALLBACK_LOCALE, 1);
    }
}

static void es_trim_heap(void) {
#ifdef __GLIBC__
    malloc_trim(0);
#endif
}

static char *es_ensure_buf(char **buf, size_t *cap, size_t need) {
    if (*cap >= need && *buf) {
        return *buf;
    }
    size_t ncap = *cap ? *cap : 4096;
    while (ncap < need) {
        ncap *= 2;
    }
    char *p = realloc(*buf, ncap);
    if (!p) {
        return *buf;
    }
    *buf = p;
    *cap = ncap;
    return p;
}

static void es_init_state(void) {
    memset(&g_es, 0, sizeof(g_es));
    es_init_locale();
    g_es.last_status = ES_EXIT_OK;
    g_es.next_job_id = 1;
    g_es.highlight_enabled = ES_ENABLE_HIGHLIGHT;
    g_es.autosuggest_enabled = ES_ENABLE_AUTOSUGGEST;
    g_es.ls_icons_enabled = ES_ENABLE_LS_ICONS;
    g_es.auto_ls_enabled = ES_ENABLE_AUTO_LS;
    strncpy(g_es.prompt_fmt, ES_DEFAULT_PROMPT, sizeof(g_es.prompt_fmt) - 1);
    strncpy(g_es.rprompt_fmt, ES_DEFAULT_RPROMPT, sizeof(g_es.rprompt_fmt) - 1);

    const char *home = getenv("HOME");
    if (!home || !*home) {
        struct passwd *pw = getpwuid(getuid());
        if (pw && pw->pw_dir) {
            home = pw->pw_dir;
            setenv("HOME", home, 1);
        } else {
            home = ".";
        }
    }

    char tmp[ES_MAX_PATH];
    snprintf(tmp, sizeof(tmp), "%s%s", home, ES_CONFIG_FILE);
    g_es.config_path = strdup(tmp);
    snprintf(tmp, sizeof(tmp), "%s%s", home, ES_CACHE_SUBDIR);
    g_es.cache_path = strdup(tmp);
    snprintf(tmp, sizeof(tmp), "%s%s", home, ES_HISTORY_FILE);
    g_es.history_path = strdup(tmp);
    snprintf(tmp, sizeof(tmp), "%s%s", home, ES_DIRS_FILE);
    g_es.dirs_path = strdup(tmp);
    g_es.script_dir = NULL;
    char exe_buf[ES_MAX_PATH];
    ssize_t elen = readlink("/proc/self/exe", exe_buf, sizeof(exe_buf) - 1);
    if (elen > 0) {
        exe_buf[elen] = '\0';
        const char *cur_sh = getenv("SHELL");
        if (!cur_sh || !*cur_sh) {
            setenv("SHELL", exe_buf, 1);
        }
    }
    const char *shlvl_s = getenv("SHLVL");
    int shlvl = (shlvl_s && *shlvl_s) ? atoi(shlvl_s) : 0;
    if (shlvl < 0) shlvl = 0;
    char shlvl_buf[16];
    snprintf(shlvl_buf, sizeof(shlvl_buf), "%d", shlvl + 1);
    setenv("SHLVL", shlvl_buf, 1);
}

typedef struct {
    char kind;
    int flag;
    int ready;
    int pending;
    int val;
    unsigned int seq;
    char *cwd;
    char *key;
    char *sug;
    char *full;
} es_probe_entry;

static pthread_t g_probe_threads[ES_PROBE_WORKERS];
static int g_probe_started = 0;
static int g_probe_stop_flag = 0;
static int g_probe_dirty = 0;
static int g_probe_wake_wfd = -1;
static int g_probe_req_fd = -1;
static int g_probe_res_fd = -1;
static pthread_mutex_t g_probe_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_probe_cv = PTHREAD_COND_INITIALIZER;
static es_probe_entry g_probe_cache[ES_PROBE_CACHE_SIZE];
static unsigned int g_probe_seq = 0;

static void es_probe_entry_free(es_probe_entry *e) {
    free(e->cwd);
    free(e->key);
    free(e->sug);
    free(e->full);
    memset(e, 0, sizeof(*e));
}

static void es_probe_stop(void) {
    if (g_probe_started) {
        pthread_mutex_lock(&g_probe_mu);
        g_probe_stop_flag = 1;
        pthread_cond_broadcast(&g_probe_cv);
        pthread_mutex_unlock(&g_probe_mu);
        for (int i = 0; i < ES_PROBE_WORKERS; i++) {
            pthread_join(g_probe_threads[i], NULL);
        }
        g_probe_started = 0;
    }
    pthread_mutex_lock(&g_probe_mu);
    for (int i = 0; i < ES_PROBE_CACHE_SIZE; i++) {
        es_probe_entry_free(&g_probe_cache[i]);
    }
    g_probe_dirty = 0;
    g_probe_stop_flag = 0;
    pthread_mutex_unlock(&g_probe_mu);
    if (g_probe_wake_wfd >= 0) {
        close(g_probe_wake_wfd);
        g_probe_wake_wfd = -1;
    }
    g_probe_req_fd = -1;
    if (g_probe_res_fd >= 0) {
        close(g_probe_res_fd);
        g_probe_res_fd = -1;
    }
    es_trim_heap();
}

static size_t es_utf8_prev(const char *buf, size_t pos) {
    if (pos == 0) return 0;
    size_t p = pos - 1;
    while (p > 0 && ((unsigned char)buf[p] & 0xC0) == 0x80) p--;
    return p;
}

static size_t es_utf8_next(const char *buf, size_t len, size_t pos) {
    if (pos >= len) return len;
    unsigned char c = (unsigned char)buf[pos];
    size_t cl = 1;
    if ((c & 0x80) == 0) cl = 1;
    else if ((c & 0xE0) == 0xC0) cl = 2;
    else if ((c & 0xF0) == 0xE0) cl = 3;
    else if ((c & 0xF8) == 0xF0) cl = 4;
    return (pos + cl <= len) ? pos + cl : len;
}

static int es_utf8_vis_prefix(const char *buf, size_t pos) {
    int vis = 0;
    for (size_t i = 0; i < pos && buf[i]; ) {
        size_t step = 0;
        unsigned int cp = es_utf8_cp_at(buf + i, pos - i, &step);
        if (step == 0) break;
        vis += es_cp_width(cp);
        i += step;
    }
    return vis;
}

static int es_utf8_ci_prefix(const char *str, const char *prefix, size_t plen) {
    return es_smart_prefix(str, prefix, plen);
}

static int es_needs_path_escape(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\'' || c == '"' || c == '\\' ||
           c == '(' || c == ')' || c == '$' || c == '&' || c == ';' ||
           c == '|' || c == '<' || c == '>' || c == '*' || c == '?' ||
           c == '[' || c == ']';
}

static void es_escape_path_word(const char *src, char *dst, size_t dst_sz) {
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 2 < dst_sz; i++) {
        unsigned char c = (unsigned char)src[i];
        if (es_needs_path_escape(c)) {
            if (j + 3 >= dst_sz) break;
            dst[j++] = '\\';
        }
        dst[j++] = (char)c;
    }
    dst[j] = '\0';
}

static int es_probe_classify_sync(const char *cwd, const char *word, int dirs_only) {
    if (!word || !*word || word[0] == '-') {
        return 0;
    }
    char expanded[ES_MAX_PATH];
    const char *path = word;
    if (word[0] == '~' && (word[1] == '\0' || word[1] == '/')) {
        const char *home = getenv("HOME");
        if (home) {
            snprintf(expanded, sizeof(expanded), "%s%s", home, word + 1);
            path = expanded;
        }
    } else if (word[0] != '/' && cwd && cwd[0]) {
        snprintf(expanded, sizeof(expanded), "%s/%s", cwd, word);
        path = expanded;
    }
    struct stat st;
    if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) return 1;
        return dirs_only ? 0 : 2;
    }
    char dir[ES_MAX_PATH];
    const char *slash = strrchr(path, '/');
    const char *base = path;
    if (slash) {
        size_t dlen = (size_t)(slash - path);
        if (dlen == 0) strcpy(dir, "/");
        else if (dlen < sizeof(dir)) {
            memcpy(dir, path, dlen);
            dir[dlen] = '\0';
        } else return 0;
        base = slash + 1;
    } else {
        strcpy(dir, cwd && cwd[0] ? cwd : ".");
    }
    size_t blen = strlen(base);
    if (blen == 0) return 0;
    DIR *dp = opendir(dir);
    if (!dp) return 0;
    struct dirent *de;
    int found = 0;
    while ((de = readdir(dp)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (base[0] != '.' && de->d_name[0] == '.') continue;
        if (es_utf8_ci_prefix(de->d_name, base, blen)) {
            if (dirs_only) {
                char full[ES_MAX_PATH];
                if (strcmp(dir, "/") == 0) snprintf(full, sizeof(full), "/%s", de->d_name);
                else snprintf(full, sizeof(full), "%s/%s", dir, de->d_name);
                if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) {
                    found = 1;
                    break;
                }
            } else {
                found = 1;
                break;
            }
        }
    }
    closedir(dp);
    return found ? 3 : 0;
}

static int es_cp_is_word(unsigned int cp) {
    if ((cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z') || (cp >= '0' && cp <= '9') || cp == '_') return 1;
    if (cp >= 0x0400 && cp <= 0x04FF) return 1;
    return 0;
}

static int es_match_rank(const char *hay, const char *needle, size_t nlen) {
    if (!hay || !needle || nlen == 0) return 0;
    size_t hlen = strlen(hay);
    if (nlen > hlen) return 0;
    int best = 0;
    int prev_word = 0;
    for (size_t i = 0; i + nlen <= hlen; ) {
        if (es_smart_prefix(hay + i, needle, nlen)) {
            int at_start = (i == 0);
            int wb_before = (i == 0 || !prev_word);
            int wb_after = 1;
            if (i + nlen < hlen) {
                size_t ns = 0;
                unsigned int ncp = es_utf8_cp_at(hay + i + nlen, hlen - (i + nlen), &ns);
                wb_after = !es_cp_is_word(ncp);
            }
            int tier = 5;
            if (at_start && wb_after) tier = 1;
            else if (at_start) tier = 2;
            else if (wb_before && wb_after) tier = 3;
            else if (wb_before) tier = 4;
            int score = tier * 10000 + (int)(i < 9999 ? i : 9999);
            if (best == 0 || score < best) best = score;
        }
        size_t step = 0;
        unsigned int cp = es_utf8_cp_at(hay + i, hlen - i, &step);
        if (step == 0) break;
        prev_word = es_cp_is_word(cp);
        i += step;
    }
    if (best > 0) return best;
    char chay[ES_MAX_PATH];
    char cneedle[ES_MAX_PATH];
    size_t ch = 0, cn = 0;
    for (size_t i = 0; i < hlen && ch + 5 < sizeof(chay); ) {
        size_t step = 0;
        unsigned int cp = es_utf8_cp_at(hay + i, hlen - i, &step);
        if (step == 0) break;
        if (es_cp_is_word(cp)) {
            memcpy(chay + ch, hay + i, step);
            ch += step;
        }
        i += step;
    }
    chay[ch] = '\0';
    for (size_t i = 0; i < nlen && cn + 5 < sizeof(cneedle); ) {
        size_t step = 0;
        unsigned int cp = es_utf8_cp_at(needle + i, nlen - i, &step);
        if (step == 0) break;
        if (es_cp_is_word(cp)) {
            memcpy(cneedle + cn, needle + i, step);
            cn += step;
        }
        i += step;
    }
    cneedle[cn] = '\0';
    if (cn > 0 && ch >= cn) {
        for (size_t i = 0; i + cn <= ch; ) {
            if (es_smart_prefix(chay + i, cneedle, cn)) {
                return 60000 + (int)(i < 9999 ? i : 9999);
            }
            size_t step = 0;
            es_utf8_cp_at(chay + i, ch - i, &step);
            if (step == 0) break;
            i += step;
        }
    }
    return 0;
}

static int es_probe_suggest_sync(const char *cwd, const char *word, int only_dirs, char *out, size_t out_sz, char *out_full, size_t full_sz) {
    out[0] = '\0';
    if (out_full && full_sz > 0) out_full[0] = '\0';
    size_t wlen = strlen(word);
    if (wlen == 0 || wlen >= ES_MAX_PATH) return 0;
    char dpath[ES_MAX_PATH];
    const char *base = word;
    const char *slash = strrchr(word, '/');
    if (slash) {
        size_t dlen = (size_t)(slash - word);
        if (dlen == 0) {
            strcpy(dpath, "/");
        } else {
            char disp_dir[ES_MAX_PATH];
            if (dlen >= sizeof(disp_dir)) return 0;
            memcpy(disp_dir, word, dlen);
            disp_dir[dlen] = '\0';
            if (disp_dir[0] == '~' && (disp_dir[1] == '\0' || disp_dir[1] == '/')) {
                const char *home = getenv("HOME");
                if (home) snprintf(dpath, sizeof(dpath), "%s%s", home, disp_dir + 1);
                else snprintf(dpath, sizeof(dpath), "%s", disp_dir);
            } else if (disp_dir[0] != '/' && cwd && cwd[0]) {
                size_t clen = strlen(cwd);
                if (clen + dlen + 2 > sizeof(dpath)) return 0;
                memcpy(dpath, cwd, clen);
                dpath[clen] = '/';
                memcpy(dpath + clen + 1, disp_dir, dlen + 1);
            } else {
                snprintf(dpath, sizeof(dpath), "%s", disp_dir);
            }
        }
        base = slash + 1;
    } else {
        snprintf(dpath, sizeof(dpath), "%s", cwd && cwd[0] ? cwd : ".");
    }
    size_t blen = strlen(base);
    if (blen > 0) {
        DIR *d = opendir(dpath);
        if (d) {
            struct dirent *de;
            char best_name[ES_MAX_PATH];
            int best_rank = 0;
            int best_is_dir = 0;
            int best_is_prefix = 0;
            best_name[0] = '\0';
            while ((de = readdir(d))) {
                if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
                int rank = es_match_rank(de->d_name, base, blen);
                if (rank <= 0) continue;
                int is_prefix = es_utf8_ci_prefix(de->d_name, base, blen) && strlen(de->d_name) > blen;
                if (best_rank > 0 && rank >= best_rank) continue;
                char full[ES_MAX_PATH];
                struct stat st;
                int is_dir = 0;
                snprintf(full, sizeof(full), "%s/%s", dpath, de->d_name);
                if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) is_dir = 1;
                if (only_dirs && !is_dir) continue;
                best_rank = rank;
                best_is_dir = is_dir;
                best_is_prefix = is_prefix;
                snprintf(best_name, sizeof(best_name), "%s", de->d_name);
                if (rank == 10000) break;
            }
            closedir(d);
            if (best_rank > 0) {
                char fesc[ES_MAX_SUGGEST - 8];
                es_escape_path_word(best_name, fesc, sizeof(fesc));
                if (best_is_prefix) {
                    char esc[ES_MAX_SUGGEST - 2];
                    es_escape_path_word(best_name + blen, esc, sizeof(esc));
                    snprintf(out, out_sz, "%s%s", esc, best_is_dir ? "/" : "");
                } else {
                    snprintf(out, out_sz, " -> %s%s", fesc, best_is_dir ? "/" : "");
                }
                if (out_full && full_sz > 0) {
                    snprintf(out_full, full_sz, "%s%s", fesc, best_is_dir ? "/" : "");
                }
                return 1;
            }
        }
    }
    return 0;
}

static void *es_probe_thread_main(void *arg) {
    (void)arg;
    while (1) {
        int idx = -1;
        char kind = 0;
        int flag = 0;
        unsigned int seq = 0;
        char *cwd = NULL;
        char *word = NULL;

        pthread_mutex_lock(&g_probe_mu);
        while (!g_probe_stop_flag) {
            for (int i = 0; i < ES_PROBE_CACHE_SIZE; i++) {
                if (g_probe_cache[i].kind != 0 && g_probe_cache[i].pending == 1) {
                    idx = i;
                    break;
                }
            }
            if (idx >= 0) break;
            pthread_cond_wait(&g_probe_cv, &g_probe_mu);
        }
        if (g_probe_stop_flag || idx < 0) {
            pthread_mutex_unlock(&g_probe_mu);
            break;
        }
        es_probe_entry *e = &g_probe_cache[idx];
        e->pending = 2;
        kind = e->kind;
        flag = e->flag;
        seq = e->seq;
        cwd = e->cwd ? strdup(e->cwd) : strdup("");
        word = e->key ? strdup(e->key) : strdup("");
        pthread_mutex_unlock(&g_probe_mu);

        int val = 0;
        char sug[ES_MAX_SUGGEST];
        char full[ES_MAX_SUGGEST];
        sug[0] = '\0';
        full[0] = '\0';
        if (cwd && word && word[0]) {
            if (kind == 'C') {
                val = es_probe_classify_sync(cwd, word, flag);
            } else if (kind == 'S') {
                if (es_probe_suggest_sync(cwd, word, flag, sug, sizeof(sug), full, sizeof(full)) && sug[0]) {
                    val = 1;
                }
            } else if (kind == 'X') {
                char pbuf[ES_MAX_PATH];
                const char *p = word;
                if (word[0] != '/' && cwd[0]) {
                    snprintf(pbuf, sizeof(pbuf), "%s/%s", cwd, word);
                    p = pbuf;
                }
                val = (access(p, X_OK) == 0) ? 1 : 0;
            }
        }
        free(cwd);
        free(word);

        int notify = 0;
        pthread_mutex_lock(&g_probe_mu);
        if (!g_probe_stop_flag && g_probe_cache[idx].seq == seq && g_probe_cache[idx].kind == kind) {
            es_probe_entry *dst = &g_probe_cache[idx];
            dst->val = val;
            if (kind == 'S') {
                free(dst->sug);
                free(dst->full);
                dst->sug = sug[0] ? strdup(sug) : NULL;
                dst->full = full[0] ? strdup(full) : NULL;
            }
            dst->pending = 0;
            dst->ready = 1;
            g_probe_dirty = 1;
            notify = 1;
        }
        pthread_mutex_unlock(&g_probe_mu);

        if (notify && g_probe_wake_wfd >= 0) {
            char b = '1';
            ssize_t w = write(g_probe_wake_wfd, &b, 1);
            (void)w;
        }
    }
    return NULL;
}

static void es_probe_start(void) {
    if (g_probe_started) {
        return;
    }
    int fds[2];
    if (pipe(fds) != 0) return;
    fcntl(fds[0], F_SETFL, O_NONBLOCK);
    fcntl(fds[1], F_SETFL, O_NONBLOCK);
    fcntl(fds[0], F_SETFD, FD_CLOEXEC);
    fcntl(fds[1], F_SETFD, FD_CLOEXEC);
    g_probe_res_fd = fds[0];
    g_probe_wake_wfd = fds[1];
    g_probe_req_fd = fds[1];
    g_probe_stop_flag = 0;
    g_probe_dirty = 0;

    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setstacksize(&attr, ES_PROBE_STACK_SIZE);
    int created = 0;
    for (int i = 0; i < ES_PROBE_WORKERS; i++) {
        if (pthread_create(&g_probe_threads[i], &attr, es_probe_thread_main, NULL) == 0) {
            created++;
        }
    }
    pthread_attr_destroy(&attr);
    if (created == ES_PROBE_WORKERS) {
        g_probe_started = 1;
    } else {
        pthread_mutex_lock(&g_probe_mu);
        g_probe_stop_flag = 1;
        pthread_cond_broadcast(&g_probe_cv);
        pthread_mutex_unlock(&g_probe_mu);
        for (int i = 0; i < created; i++) {
            pthread_join(g_probe_threads[i], NULL);
        }
        close(fds[0]);
        close(fds[1]);
        g_probe_res_fd = -1;
        g_probe_wake_wfd = -1;
        g_probe_req_fd = -1;
    }
}

static es_probe_entry *es_probe_slot_locked(char kind, int flag, const char *cwd, const char *word) {
    int free_idx = -1;
    int oldest_idx = 0;
    unsigned int oldest_seq = (unsigned int)-1;
    for (int i = 0; i < ES_PROBE_CACHE_SIZE; i++) {
        es_probe_entry *e = &g_probe_cache[i];
        if (e->kind == kind && e->flag == flag &&
            e->key && strcmp(e->key, word) == 0 &&
            e->cwd && strcmp(e->cwd, cwd) == 0) {
            e->seq = ++g_probe_seq;
            return e;
        }
        if (e->kind == 0 && free_idx < 0) free_idx = i;
        if (e->pending != 2 && e->seq < oldest_seq) {
            oldest_seq = e->seq;
            oldest_idx = i;
        }
    }
    int idx = free_idx >= 0 ? free_idx : oldest_idx;
    es_probe_entry *e = &g_probe_cache[idx];
    es_probe_entry_free(e);
    e->kind = kind;
    e->flag = flag;
    e->seq = ++g_probe_seq;
    e->cwd = strdup(cwd ? cwd : "");
    e->key = strdup(word ? word : "");
    return e;
}

static void es_write_all(int fd, const char *buf, size_t n) {
    size_t off = 0;
    while (off < n) {
        ssize_t w = write(fd, buf + off, n - off);
        if (w < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (w == 0) break;
        off += (size_t)w;
    }
}

static int es_probe_query(char kind, int flag, const char *word, int *out_val, char *out_sug, size_t sug_sz, char *out_full, size_t full_sz) {
    if (!g_es.interactive || !word || !word[0]) {
        return 0;
    }
    if (!g_probe_started) {
        es_probe_start();
        if (!g_probe_started) {
            return 0;
        }
    }
    char cwd[ES_MAX_PATH];
    if (!getcwd(cwd, sizeof(cwd))) cwd[0] = '\0';
    int ret = 0;
    int wake = 0;
    pthread_mutex_lock(&g_probe_mu);
    es_probe_entry *e = es_probe_slot_locked(kind, flag, cwd, word);
    if (e->ready) {
        if (out_val) *out_val = e->val;
        if (out_sug && sug_sz > 0) snprintf(out_sug, sug_sz, "%s", e->sug ? e->sug : "");
        if (out_full && full_sz > 0) snprintf(out_full, full_sz, "%s", e->full ? e->full : "");
        ret = 1;
    } else if (!e->pending) {
        e->pending = 1;
        wake = 1;
    }
    if (wake) {
        pthread_cond_signal(&g_probe_cv);
    }
    pthread_mutex_unlock(&g_probe_mu);
    return ret;
}

static int es_probe_drain(void) {
    if (g_probe_res_fd < 0) return 0;
    char tmp[64];
    while (read(g_probe_res_fd, tmp, sizeof(tmp)) > 0) {
    }
    int updated = 0;
    pthread_mutex_lock(&g_probe_mu);
    if (g_probe_dirty) {
        updated = 1;
        g_probe_dirty = 0;
    }
    pthread_mutex_unlock(&g_probe_mu);
    return updated;
}

static void es_free_state(void) {
    for (int i = 0; i < g_es.history_count; i++) {
        free(g_es.history[i]);
        free(g_es.hist_cwd[i]);
    }
    for (int i = 0; i < g_es.alias_count; i++) {
        free(g_es.aliases[i].name);
        free(g_es.aliases[i].value);
    }
    for (int i = 0; i < g_es.var_count; i++) {
        free(g_es.vars[i].name);
        free(g_es.vars[i].value);
    }
    for (int i = 0; i < g_es.func_count; i++) {
        free(g_es.funcs[i].name);
        free(g_es.funcs[i].body);
    }
    for (int i = 0; i < g_es.bind_count; i++) {
        free(g_es.binds[i].spec);
        free(g_es.binds[i].cmd);
    }
    for (int i = 0; i < g_es.dir_count; i++) {
        free(g_es.dirs[i].path);
    }
    for (int i = 0; i < ES_MAX_JOBS; i++) {
        free(g_es.jobs[i].cmd);
    }
    for (int i = 0; i < g_es.watched_count; i++) {
        free(g_es.watched[i].path);
    }
    free(g_es.config_path);
    free(g_es.cache_path);
    free(g_es.history_path);
    free(g_es.dirs_path);
    free(g_es.script_dir);
    free(g_es.render_out);
    free(g_es.render_hl);
    es_probe_stop();
}

static char *g_dir_stack[64];
static int g_dir_stack_count = 0;

static void es_print_help(void) {
    printf("%s (%s) - interactive shell\n\n", ES_NAME, ES_FULL_NAME);

    printf("USAGE:\n");
    printf("  %s                              Start interactive shell session\n", ES_NAME);
    printf("  %s -c <command...>              Execute command string\n", ES_NAME);
    printf("  %s <script> [args...]           Execute script file\n", ES_NAME);
    printf("  %s -h, --help                   Show this help screen\n", ES_NAME);
    printf("\n");

    printf("FILES:\n");
    printf("  Config:                         ~%s\n", ES_CONFIG_FILE);
    printf("  History:                        ~%s\n", ES_HISTORY_FILE);
    printf("  Directory frecency:             ~%s\n", ES_DIRS_FILE);
    printf("\n");

    printf("SYNTAX & FLOW:\n");
    printf("  set name = value                Assign shell variable (also: set name value)\n");
    printf("  set -x name = value             Assign and export variable\n");
    printf("  name=value                      Bash-style assignment\n");
    printf("  VAR=val cmd [args]              Temporary env var for a single command\n");
    printf("  export name = value             Export variable\n");
    printf("  unset name                      Remove variable\n");
    printf("  $name, ${name}, ${name:-d}      Expand variable / default value\n");
    printf("  $?, $status, $$, $#, $@         Exit status, PID, arg count, all args\n");
    printf("  $(cmd), $((expr))               Command substitution, arithmetic\n");
    printf("  fn greet; echo $1; end          Define function (also: function, func() {})\n");
    printf("  if cond; ...; else; ...; end    Conditional (also: elif, fi)\n");
    printf("  for x in a b; ...; end          Loop (also: for ((i=0;i<5;i++)), do/done)\n");
    printf("  while cond; ...; end            While/until loop (also: do/done)\n");
    printf("  case $x in pat) ... ;; esac     Pattern matching\n");
    printf("  |, &&, ||, ;, &, >, >>, <, 2>, 2>&1, *, ?, ~, #\n\n");

    printf("IMPORTANT COMMANDS & EXAMPLES:\n");
    printf("  check [prompt]                  Prompt on stderr and read line into $REPLY\n");
    printf("                                  Example: check \"Name: \"; echo \"Hi $REPLY\"\n");
    printf("                                  Example: set ans = $(check \"Continue? \")\n");
    printf("  read [-r] [-p prompt] [var]     Read line from stdin into var (default: REPLY)\n");
    printf("                                  Example: read -r -p \"Token: \" tok\n");
    printf("  echo [-n] [-e] [-E] [-s]        Print args (-e enables \\n, \\t, \\xHH, \\e, \\c)\n");
    printf("                                  Example: echo -e \"line1\\nline2\"\n");
    printf("  printf [-v var] fmt [args]      Formatted output (%%s, %%d, %%x, %%f, escapes)\n");
    printf("                                  Example: printf -v msg \"0x%%02x\\n\" 255\n");
    printf("  test / [ expr ]                 File/string/int checks (-f,-d,-L,-r,-w,-x,-s,=,-eq)\n");
    printf("                                  Example: [ -f config.txt ] && echo ok\n");
    printf("  command [-v|-V|-p] cmd          Run external command bypassing aliases/functions\n");
    printf("                                  Example: command -v ls\n");
    printf("  cd / z <query>                  Change directory or jump by frecency\n");
    printf("                                  Example: z proj\n");
    printf("  ls [-l] [-a] [-1] [path]        List directory entries with icons and colors\n");
    printf("  open <file...>                  Print text file with syntax highlighting and line numbers\n");
    printf("  get [file]                      Open piped input or file in vim-style highlighted pager\n");
    printf("  rg [opts] <pattern> [path...]   Search file contents recursively with highlighting\n");
    printf("  fd [opts] [pattern] [path...]   Find files and directories with icons and highlighting\n");
    printf("  source / . <file>               Execute file in current shell context\n");
    printf("  include <file...>               Include file relative to current script dir\n");
    printf("  alias name = \"cmd\"              Create alias (unalias name to remove)\n");
    printf("  abbr [name value]               Manage command abbreviations\n");
    printf("  bind <key> \"cmd\"                Bind key sequence (e.g. bind alt-e \"nvim\")\n");
    printf("  has <cmd...>                    Exit 0 if cmd/builtin/alias/function exists\n");
    printf("                                  Example: has git && git status\n");
    printf("  exists <var...>                 Exit 0 if variable is set and non-empty\n");
    printf("                                  Example: exists NVIM && echo \"in nvim\"\n");
    printf("  is_interactive                  Exit 0 in interactive session\n");
    printf("  type / which <cmd...>           Show command type or path in $PATH\n");
    printf("  jobs / fg / bg / disown         Manage background jobs\n");
    printf("  set_color <color>               Set terminal output color\n");
    printf("  functions, count, return        Inspect functions, count args, return status\n");
    printf("  ulimit [-H|-S] [-a|-c|-d|-e|-f|-l|-m|-n|-p|-q|-r|-s|-t|-u|-v|-x] [val]\n");
    printf("                                  Display or modify resource limits\n");
    printf("                                  Example: ulimit -e; ulimit -n 4096\n");
    printf("  umask [-S] [mode]               Display or set file creation mask\n");
    printf("  eval / exec / builtin / wait    Evaluate, replace, run builtin, wait PID/job\n");
    printf("  kill [-l|-SIG] pid|%%job         Send signal to process or job\n");
    printf("  pushd / popd / dirs             Manage directory stack\n");
    printf("  shift [n], hash [-r], :         Shift args, cache stub, no-op true\n");
    printf("  env, history, clear, pwd, true, false, exit, help\n\n");

    printf("PROMPT TOKENS:\n");
    printf("  {token} or {token:color}        Example: {user:red} {dir:blue} {sym} \n");
    printf("  Tokens:                         user, host, dir, git, sym\n");
    printf("  Colors:                         red, green, yellow, blue, magenta, cyan,\n");
    printf("                                  white, gray, bold, dim, normal, reset\n");
    printf("\n");

    printf("KEYBINDINGS:\n");
    printf("  Ctrl+A / Home                   Start of line\n");
    printf("  Ctrl+E / End                    End of line\n");
    printf("  Ctrl+B / Left, Ctrl+F / Right   Move char / accept autosuggestion\n");
    printf("  Ctrl+Left / Ctrl+Right          Jump previous / next word\n");
    printf("  Ctrl+R                          Interactive history search\n");
    printf("  Ctrl+V                          Paste from clipboard\n");
    printf("  Ctrl+U / Ctrl+K                 Kill to start / end of line\n");
    printf("  Ctrl+W / Ctrl+Backspace         Delete word backward\n");
    printf("  Ctrl+D                          Delete char / exit on empty line\n");
    printf("  Ctrl+L                          Clear screen and redraw\n");
    printf("  Ctrl+C                          Clear current line\n");
    printf("  Ctrl+P / Up, Ctrl+N / Down      History navigation\n");
    printf("  Tab                             Completion menu\n");
}

static void es_create_default_config(void) {
    ensure_dirs();
    FILE *fp = fopen(g_es.config_path, "w");
    if (!fp) {
        return;
    }
    fprintf(fp, "set prompt = \"{user:red} {dir:blue} {sym} \"\n");
    fprintf(fp, "set rprompt = \"{git:yellow}\"\n");
    fprintf(fp, "set highlight = 1\n");
    fprintf(fp, "set autosuggest = 1\n");
    fprintf(fp, "set ls_icons = 1\n");
    fprintf(fp, "alias ll = \"ls -la\"\n");
    fprintf(fp, "alias la = \"ls -a\"\n");
    fprintf(fp, "if is_interactive\n");
    fprintf(fp, "  if exists NVIM\n");
    fprintf(fp, "    clear\n");
    fprintf(fp, "  else\n");
    fprintf(fp, "    clear\n");
    fprintf(fp, "    if has fastfetch\n");
    fprintf(fp, "      fastfetch\n");
    fprintf(fp, "      echo \"\"\n");
    fprintf(fp, "    end\n");
    fprintf(fp, "  end\n");
    fprintf(fp, "end\n");
    fclose(fp);
}

static long es_stat_mtime_nsec(const struct stat *st);

static int es_cwd_eq(const char *a, const char *b) {
    if (!a || !b) {
        return 0;
    }
    size_t la = strlen(a);
    size_t lb = strlen(b);
    while (la > 1 && a[la - 1] == '/') {
        la--;
    }
    while (lb > 1 && b[lb - 1] == '/') {
        lb--;
    }
    if (la != lb) {
        return 0;
    }
    return strncmp(a, b, la) == 0;
}

static void es_history_remove_at(int idx) {
    if (idx < 0 || idx >= g_es.history_count) {
        return;
    }
    free(g_es.history[idx]);
    free(g_es.hist_cwd[idx]);
    int tail = g_es.history_count - 1 - idx;
    if (tail > 0) {
        memmove(&g_es.history[idx], &g_es.history[idx + 1], sizeof(char *) * (size_t)tail);
        memmove(&g_es.hist_cwd[idx], &g_es.hist_cwd[idx + 1], sizeof(char *) * (size_t)tail);
        memmove(&g_es.hist_ts[idx], &g_es.hist_ts[idx + 1], sizeof(long) * (size_t)tail);
    }
    g_es.history_count--;
}

static void es_history_sort(void) {
    for (int i = 1; i < g_es.history_count; i++) {
        char *cmd = g_es.history[i];
        char *cwd = g_es.hist_cwd[i];
        long ts = g_es.hist_ts[i];
        int j = i - 1;
        while (j >= 0 && g_es.hist_ts[j] > ts) {
            g_es.history[j + 1] = g_es.history[j];
            g_es.hist_cwd[j + 1] = g_es.hist_cwd[j];
            g_es.hist_ts[j + 1] = g_es.hist_ts[j];
            j--;
        }
        g_es.history[j + 1] = cmd;
        g_es.hist_cwd[j + 1] = cwd;
        g_es.hist_ts[j + 1] = ts;
    }
}

static void es_history_add_impl(const char *line, const char *cwd, long ts, int is_merge) {
    if (!line || !*line) {
        return;
    }
    const char *same_cwd = (cwd && cwd[0]) ? cwd : NULL;
    long norm_ts = (ts > 0) ? ts : 0;
    if (is_merge && !same_cwd && norm_ts == 0) {
        for (int i = g_es.history_count - 1; i >= 0; i--) {
            if (strcmp(g_es.history[i], line) == 0) {
                return;
            }
        }
    }
    for (int i = g_es.history_count - 1; i >= 0; i--) {
        if (strcmp(g_es.history[i], line) == 0) {
            int cwd_match = (!same_cwd && !g_es.hist_cwd[i]) ||
                            (same_cwd && g_es.hist_cwd[i] && es_cwd_eq(g_es.hist_cwd[i], same_cwd));
            if (cwd_match) {
                if (is_merge) {
                    if (norm_ts > g_es.hist_ts[i]) {
                        g_es.hist_ts[i] = norm_ts;
                    }
                    return;
                }
                char *keep_cmd = g_es.history[i];
                char *keep_cwd = g_es.hist_cwd[i];
                long keep_ts = (norm_ts > g_es.hist_ts[i]) ? norm_ts : g_es.hist_ts[i];
                if (same_cwd && (!keep_cwd || strcmp(keep_cwd, same_cwd) != 0)) {
                    free(keep_cwd);
                    keep_cwd = strdup(same_cwd);
                }
                if (i < g_es.history_count - 1) {
                    int tail = g_es.history_count - 1 - i;
                    memmove(&g_es.history[i], &g_es.history[i + 1], sizeof(char *) * (size_t)tail);
                    memmove(&g_es.hist_cwd[i], &g_es.hist_cwd[i + 1], sizeof(char *) * (size_t)tail);
                    memmove(&g_es.hist_ts[i], &g_es.hist_ts[i + 1], sizeof(long) * (size_t)tail);
                }
                int last = g_es.history_count - 1;
                g_es.history[last] = keep_cmd;
                g_es.hist_cwd[last] = keep_cwd;
                g_es.hist_ts[last] = keep_ts;
                return;
            }
        }
    }
    if (!is_merge && same_cwd) {
        for (int i = g_es.history_count - 1; i >= 0; i--) {
            if (!g_es.hist_cwd[i] && g_es.hist_ts[i] == 0 && strcmp(g_es.history[i], line) == 0) {
                es_history_remove_at(i);
            }
        }
    }
    if (g_es.history_count >= ES_MAX_HISTORY) {
        int evict_idx = 0;
        long oldest_ts = g_es.hist_ts[0];
        for (int i = 1; i < g_es.history_count; i++) {
            if (g_es.hist_ts[i] < oldest_ts) {
                oldest_ts = g_es.hist_ts[i];
                evict_idx = i;
            }
        }
        if (is_merge && norm_ts <= oldest_ts) {
            return;
        }
        es_history_remove_at(evict_idx);
    }
    int idx = g_es.history_count++;
    g_es.history[idx] = strdup(line);
    g_es.hist_cwd[idx] = same_cwd ? strdup(same_cwd) : NULL;
    g_es.hist_ts[idx] = norm_ts;
}

static void es_history_add_ex(const char *line, const char *cwd, long ts) {
    es_history_add_impl(line, cwd, ts, 0);
}

static void es_history_add_cwd(const char *line, const char *cwd) {
    es_history_add_ex(line, cwd, (long)time(NULL));
}

static void es_history_add(const char *line) {
    char cwd[ES_MAX_PATH];
    if (getcwd(cwd, sizeof(cwd))) {
        es_history_add_cwd(line, cwd);
    } else {
        es_history_add_cwd(line, NULL);
    }
}

static void es_record_history_stat(void) {
    struct stat st;
    if (g_es.history_path && stat(g_es.history_path, &st) == 0) {
        g_es.hist_mtime = st.st_mtime;
        g_es.hist_mtime_nsec = es_stat_mtime_nsec(&st);
        g_es.hist_size = st.st_size;
    }
}

static void es_load_history_merge(int clear_first) {
    if (!g_es.history_path || !g_es.history_path[0]) {
        return;
    }
    FILE *fp = fopen(g_es.history_path, "r");
    if (!fp) {
        return;
    }
    if (clear_first) {
        for (int i = 0; i < g_es.history_count; i++) {
            free(g_es.history[i]);
            free(g_es.hist_cwd[i]);
            g_es.history[i] = NULL;
            g_es.hist_cwd[i] = NULL;
            g_es.hist_ts[i] = 0;
        }
        g_es.history_count = 0;
    }
    char line[ES_MAX_LINE + ES_MAX_PATH + 64];
    while (fgets(line, sizeof(line), fp)) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if (len == 0) continue;
        if (line[0] == '\x1f') {
            char *s1 = line + 1;
            char *s2 = strchr(s1, '\x1f');
            if (s2) {
                *s2 = '\0';
                char *s3 = strchr(s2 + 1, '\x1f');
                if (s3) {
                    *s3 = '\0';
                    long ts = atol(s1);
                    const char *cwd = (s2 + 1);
                    const char *cmd = (s3 + 1);
                    if (cmd[0]) {
                        es_history_add_impl(cmd, cwd[0] ? cwd : NULL, ts, 1);
                    }
                    continue;
                }
            }
        }
        es_history_add_impl(line, NULL, 0, 1);
    }
    fclose(fp);
    es_history_sort();
    es_record_history_stat();
}

static void es_load_history(void) {
    es_load_history_merge(1);
}

static void es_maybe_sync_history(void) {
    struct stat st;
    if (!g_es.history_path || stat(g_es.history_path, &st) != 0) {
        return;
    }
    long nsec = es_stat_mtime_nsec(&st);
    if (st.st_mtime != g_es.hist_mtime || nsec != g_es.hist_mtime_nsec || st.st_size != g_es.hist_size) {
        es_load_history_merge(0);
    }
}

static void es_save_history(void) {
    ensure_dirs();
    char tmp_path[ES_MAX_PATH + 32];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp.%ld", g_es.history_path, (long)getpid());
    FILE *fp = fopen(tmp_path, "w");
    if (!fp) {
        return;
    }
    for (int i = 0; i < g_es.history_count; i++) {
        fprintf(fp, "\x1f%ld\x1f%s\x1f%s\n",
                g_es.hist_ts[i],
                g_es.hist_cwd[i] ? g_es.hist_cwd[i] : "",
                g_es.history[i]);
    }
    if (fflush(fp) != 0 || fclose(fp) != 0) {
        unlink(tmp_path);
        return;
    }
    if (rename(tmp_path, g_es.history_path) != 0) {
        unlink(tmp_path);
        return;
    }
    es_record_history_stat();
}

static void es_load_dirs(void) {
    FILE *fp = fopen(g_es.dirs_path, "r");
    if (!fp) {
        return;
    }
    char line[ES_MAX_PATH + 64];
    while (fgets(line, sizeof(line), fp) && g_es.dir_count < ES_MAX_DIRS) {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        char *t1 = strchr(line, '\t');
        if (!t1) {
            continue;
        }
        *t1 = '\0';
        char *t2 = strchr(t1 + 1, '\t');
        if (!t2) {
            continue;
        }
        *t2 = '\0';
        es_dir_entry *e = &g_es.dirs[g_es.dir_count++];
        e->score = atoi(line);
        e->last_ts = atol(t1 + 1);
        e->path = strdup(t2 + 1);
    }
    fclose(fp);
}

static void es_save_dirs(void) {
    ensure_dirs();
    FILE *fp = fopen(g_es.dirs_path, "w");
    if (!fp) {
        return;
    }
    for (int i = 0; i < g_es.dir_count; i++) {
        fprintf(fp, "%d\t%ld\t%s\n", g_es.dirs[i].score, g_es.dirs[i].last_ts, g_es.dirs[i].path);
    }
    fclose(fp);
}

static void es_record_dir(const char *path) {
    if (!path || !*path) {
        return;
    }
    long now = (long)time(NULL);
    for (int i = 0; i < g_es.dir_count; i++) {
        if (strcmp(g_es.dirs[i].path, path) == 0) {
            g_es.dirs[i].score++;
            g_es.dirs[i].last_ts = now;
            es_save_dirs();
            return;
        }
    }
    if (g_es.dir_count < ES_MAX_DIRS) {
        es_dir_entry *e = &g_es.dirs[g_es.dir_count++];
        e->path = strdup(path);
        e->score = 1;
        e->last_ts = now;
        es_save_dirs();
    }
}

static int es_cp_is_upper(unsigned int cp) {
    return (cp >= 'A' && cp <= 'Z') || (cp >= 0x0410 && cp <= 0x042F) || cp == 0x0401;
}

static unsigned int es_cp_lower(unsigned int cp) {
    if (cp >= 'A' && cp <= 'Z') return cp + 32;
    if (cp >= 0x0410 && cp <= 0x042F) return cp + 0x20;
    if (cp == 0x0401) return 0x0451;
    return cp;
}

static int es_has_upper(const char *s, size_t len) {
    for (size_t i = 0; i < len && s[i]; ) {
        size_t step = 0;
        unsigned int cp = es_utf8_cp_at(s + i, len - i, &step);
        if (step == 0) break;
        if (es_cp_is_upper(cp)) return 1;
        i += step;
    }
    return 0;
}

static int es_smart_prefix(const char *str, const char *prefix, size_t plen) {
    if (plen == 0) return 1;
    if (!str) return 0;
    int cs = es_has_upper(prefix, plen);
    size_t si = 0, pi = 0;
    size_t slen = strlen(str);
    while (pi < plen) {
        if (si >= slen) return 0;
        size_t sstep = 0, pstep = 0;
        unsigned int sc = es_utf8_cp_at(str + si, slen - si, &sstep);
        unsigned int pc = es_utf8_cp_at(prefix + pi, plen - pi, &pstep);
        if (sstep == 0 || pstep == 0) return 0;
        if (!cs) {
            sc = es_cp_lower(sc);
            pc = es_cp_lower(pc);
        }
        if (sc != pc) return 0;
        si += sstep;
        pi += pstep;
    }
    return 1;
}

static int es_smart_eq(const char *a, const char *query) {
    if (!a || !query) return 0;
    size_t qlen = strlen(query);
    if (!es_has_upper(query, qlen)) {
        return es_smart_prefix(a, query, qlen) && strlen(a) == qlen;
    }
    return strcmp(a, query) == 0;
}

static int ci_contains(const char *hay, const char *needle) {
    if (!needle || !*needle) {
        return 1;
    }
    if (!hay || !*hay) {
        return 0;
    }
    size_t nlen = strlen(needle);
    size_t hlen = strlen(hay);
    int cs = es_has_upper(needle, nlen);
    for (size_t i = 0; i < hlen; ) {
        size_t si = i, pi = 0;
        int match = 1;
        while (pi < nlen) {
            if (si >= hlen) { match = 0; break; }
            size_t sstep = 0, pstep = 0;
            unsigned int sc = es_utf8_cp_at(hay + si, hlen - si, &sstep);
            unsigned int pc = es_utf8_cp_at(needle + pi, nlen - pi, &pstep);
            if (sstep == 0 || pstep == 0) { match = 0; break; }
            if (!cs) {
                sc = es_cp_lower(sc);
                pc = es_cp_lower(pc);
            }
            if (sc != pc) { match = 0; break; }
            si += sstep;
            pi += pstep;
        }
        if (match) return 1;
        size_t step = 0;
        es_utf8_cp_at(hay + i, hlen - i, &step);
        if (step == 0) break;
        i += step;
    }
    return 0;
}

static const char *es_path_basename(const char *path) {
    if (!path || !*path) {
        return "";
    }
    size_t plen = strlen(path);
    while (plen > 1 && path[plen - 1] == '/') {
        plen--;
    }
    const char *slash = NULL;
    for (size_t i = 0; i < plen; i++) {
        if (path[i] == '/') {
            slash = path + i;
        }
    }
    return slash ? slash + 1 : path;
}

static const char *es_find_dir(const char *query) {
    if (!query || !*query) {
        return NULL;
    }
    long now = (long)time(NULL);
    double best_rank = -1.0;
    const char *best_path = NULL;
    int has_slash = strchr(query, '/') != NULL;
    size_t qlen = strlen(query);
    char cwd[ES_MAX_PATH] = "";
    if (!getcwd(cwd, sizeof(cwd))) {
        cwd[0] = '\0';
    }
    for (int i = 0; i < g_es.dir_count; i++) {
        es_dir_entry *e = &g_es.dirs[i];
        if (strcmp(e->path, cwd) == 0) {
            continue;
        }
        const char *base = es_path_basename(e->path);
        if (has_slash) {
            if (!ci_contains(e->path, query)) {
                continue;
            }
        } else {
            if (!*base || !ci_contains(base, query)) {
                continue;
            }
        }
        struct stat st;
        if (stat(e->path, &st) != 0 || !S_ISDIR(st.st_mode)) {
            continue;
        }
        long age = now - e->last_ts;
        double recency = age < 3600 ? 4.0 : (age < 86400 ? 2.0 : (age < 604800 ? 1.5 : 1.0));
        double bonus = 1.0;
        if (es_smart_eq(base, query)) {
            bonus = 4.0;
        } else if (es_smart_prefix(base, query, qlen)) {
            bonus = 2.0;
        }
        double rank = (double)e->score * recency * bonus;
        if (rank > best_rank) {
            best_rank = rank;
            best_path = e->path;
        }
    }
    return best_path;
}

static char *es_get_var(const char *name) {
    if (!name || !*name) {
        return NULL;
    }
    for (int i = 0; i < g_es.var_count; i++) {
        if (strcmp(g_es.vars[i].name, name) == 0) {
            return g_es.vars[i].value;
        }
    }
    return getenv(name);
}

static void es_set_var(const char *name, const char *value, int do_export) {
    if (!name || !*name) {
        return;
    }
    if (strcmp(name, "prompt") == 0) {
        strncpy(g_es.prompt_fmt, value, sizeof(g_es.prompt_fmt) - 1);
        g_es.prompt_fmt[sizeof(g_es.prompt_fmt) - 1] = '\0';
    } else if (strcmp(name, "rprompt") == 0) {
        strncpy(g_es.rprompt_fmt, value, sizeof(g_es.rprompt_fmt) - 1);
        g_es.rprompt_fmt[sizeof(g_es.rprompt_fmt) - 1] = '\0';
    } else if (strcmp(name, "highlight") == 0) {
        g_es.highlight_enabled = (strcmp(value, "0") != 0 && strcmp(value, "false") != 0);
    } else if (strcmp(name, "autosuggest") == 0) {
        g_es.autosuggest_enabled = (strcmp(value, "0") != 0 && strcmp(value, "false") != 0);
    } else if (strcmp(name, "ls_icons") == 0) {
        g_es.ls_icons_enabled = (strcmp(value, "0") != 0 && strcmp(value, "false") != 0);
    } else if (strcmp(name, "auto_ls") == 0) {
        g_es.auto_ls_enabled = (strcmp(value, "0") != 0 && strcmp(value, "false") != 0);
    }

    for (int i = 0; i < g_es.var_count; i++) {
        if (strcmp(g_es.vars[i].name, name) == 0) {
            free(g_es.vars[i].value);
            g_es.vars[i].value = strdup(value ? value : "");
            if (do_export || getenv(name) != NULL) {
                setenv(name, value ? value : "", 1);
            }
            return;
        }
    }
    if (g_es.var_count < ES_MAX_VARS) {
        g_es.vars[g_es.var_count].name = strdup(name);
        g_es.vars[g_es.var_count].value = strdup(value ? value : "");
        g_es.var_count++;
    }
    if (do_export) {
        setenv(name, value ? value : "", 1);
    }
}

static void es_unset_var(const char *name) {
    for (int i = 0; i < g_es.var_count; i++) {
        if (strcmp(g_es.vars[i].name, name) == 0) {
            free(g_es.vars[i].name);
            free(g_es.vars[i].value);
            g_es.vars[i] = g_es.vars[g_es.var_count - 1];
            g_es.var_count--;
            break;
        }
    }
    unsetenv(name);
}

static char *es_get_alias(const char *name) {
    for (int i = 0; i < g_es.alias_count; i++) {
        if (strcmp(g_es.aliases[i].name, name) == 0) {
            return g_es.aliases[i].value;
        }
    }
    return NULL;
}

static void es_set_alias(const char *name, const char *value) {
    for (int i = 0; i < g_es.alias_count; i++) {
        if (strcmp(g_es.aliases[i].name, name) == 0) {
            free(g_es.aliases[i].value);
            g_es.aliases[i].value = strdup(value);
            return;
        }
    }
    if (g_es.alias_count < ES_MAX_ALIASES) {
        g_es.aliases[g_es.alias_count].name = strdup(name);
        g_es.aliases[g_es.alias_count].value = strdup(value);
        g_es.alias_count++;
    }
}

static int es_unset_alias(const char *name) {
    for (int i = 0; i < g_es.alias_count; i++) {
        if (strcmp(g_es.aliases[i].name, name) == 0) {
            free(g_es.aliases[i].name);
            free(g_es.aliases[i].value);
            g_es.aliases[i] = g_es.aliases[g_es.alias_count - 1];
            g_es.alias_count--;
            return 1;
        }
    }
    return 0;
}

static char *es_get_func(const char *name) {
    for (int i = 0; i < g_es.func_count; i++) {
        if (strcmp(g_es.funcs[i].name, name) == 0) {
            return g_es.funcs[i].body;
        }
    }
    return NULL;
}

static void es_set_func(const char *name, const char *body) {
    for (int i = 0; i < g_es.func_count; i++) {
        if (strcmp(g_es.funcs[i].name, name) == 0) {
            free(g_es.funcs[i].body);
            g_es.funcs[i].body = strdup(body);
            return;
        }
    }
    if (g_es.func_count < ES_MAX_FUNCS) {
        g_es.funcs[g_es.func_count].name = strdup(name);
        g_es.funcs[g_es.func_count].body = strdup(body);
        g_es.func_count++;
    }
}

static void es_add_job(pid_t pid, const char *cmd) {
    for (int i = 0; i < ES_MAX_JOBS; i++) {
        if (!g_es.jobs[i].active) {
            g_es.jobs[i].pid = pid;
            g_es.jobs[i].id = g_es.next_job_id++;
            g_es.jobs[i].active = 1;
            free(g_es.jobs[i].cmd);
            g_es.jobs[i].cmd = strdup(cmd ? cmd : "");
            if (g_es.interactive) {
            }
            return;
        }
    }
}

static void es_reap_jobs(int announce) {
    for (int i = 0; i < ES_MAX_JOBS; i++) {
        if (!g_es.jobs[i].active) {
            continue;
        }
        int status = 0;
        pid_t r = waitpid(g_es.jobs[i].pid, &status, WNOHANG);
        if (r > 0) {
            (void)announce;
            free(g_es.jobs[i].cmd);
            g_es.jobs[i].cmd = NULL;
            g_es.jobs[i].active = 0;
        }
    }
}

static int es_lookup_in_path(const char *cmd, char *out, size_t out_sz) {
    if (!cmd || !*cmd) {
        return 0;
    }
    if (strchr(cmd, '/')) {
        if (access(cmd, X_OK) == 0) {
            if (out && out_sz > 0) {
                snprintf(out, out_sz, "%s", cmd);
            }
            return 1;
        }
        return 0;
    }
    const char *path = getenv("PATH");
    if (!path) {
        return 0;
    }
    char full[ES_MAX_PATH];
    const char *p = path;
    while (*p) {
        const char *colon = strchr(p, ':');
        size_t dlen = colon ? (size_t)(colon - p) : strlen(p);
        if (dlen > 0 && dlen + strlen(cmd) + 2 < sizeof(full)) {
            memcpy(full, p, dlen);
            full[dlen] = '/';
            strcpy(full + dlen + 1, cmd);
            struct stat st;
            if (stat(full, &st) == 0 && !S_ISDIR(st.st_mode) && access(full, X_OK) == 0) {
                if (out && out_sz > 0) {
                    snprintf(out, out_sz, "%s", full);
                }
                return 1;
            }
        }
        if (!colon) break;
        p = colon + 1;
    }
    return 0;
}

static char *es_find_in_path(const char *cmd) {
    char full[ES_MAX_PATH];
    if (es_lookup_in_path(cmd, full, sizeof(full))) {
        return strdup(full);
    }
    return NULL;
}

static int es_is_in_path(const char *cmd) {
    return es_lookup_in_path(cmd, NULL, 0);
}

static void es_get_git_branch(char *out, size_t out_sz) {
    out[0] = '\0';
    char dir[ES_MAX_PATH];
    if (!getcwd(dir, sizeof(dir))) {
        return;
    }
    while (1) {
        char head_path[ES_MAX_PATH + 32];
        snprintf(head_path, sizeof(head_path), "%s/.git/HEAD", dir);
        FILE *fp = fopen(head_path, "r");
        if (fp) {
            char line[256];
            if (fgets(line, sizeof(line), fp)) {
                size_t l = strlen(line);
                while (l > 0 && (line[l - 1] == '\n' || line[l - 1] == '\r')) {
                    line[--l] = '\0';
                }
                const char *prefix = "ref: refs/heads/";
                if (strncmp(line, prefix, strlen(prefix)) == 0) {
                    snprintf(out, out_sz, "(%.120s)", line + strlen(prefix));
                } else if (l >= 7) {
                    snprintf(out, out_sz, "(%.7s)", line);
                }
            }
            fclose(fp);
            return;
        }
        if (strcmp(dir, "/") == 0) {
            break;
        }
        char *slash = strrchr(dir, '/');
        if (!slash) {
            break;
        }
        if (slash == dir) {
            dir[1] = '\0';
        } else {
            *slash = '\0';
        }
    }
}

static void append_str(char *out, size_t out_sz, size_t *pos, const char *s) {
    while (*s && *pos + 1 < out_sz) {
        out[(*pos)++] = *s++;
    }
    out[*pos] = '\0';
}

static void es_shorten_path(const char *path, char *out, size_t out_sz, int max_cols) {
    if (!path || !out || out_sz == 0) {
        return;
    }
    if (max_cols < 8) {
        max_cols = 8;
    }
    size_t plen = strlen(path);
    if (es_utf8_vis_prefix(path, plen) <= max_cols) {
        snprintf(out, out_sz, "%s", path);
        return;
    }
    int is_home = (path[0] == '~' && (path[1] == '/' || path[1] == '\0'));
    int is_abs = (path[0] == '/');
    const char *p = path;
    if (is_home) {
        p = (path[1] == '/') ? path + 2 : path + 1;
    } else if (is_abs) {
        p = path + 1;
    }
    const char *segs[128];
    size_t seglens[128];
    int nsegs = 0;
    while (*p && nsegs < 128) {
        while (*p == '/') p++;
        if (!*p) break;
        const char *start = p;
        while (*p && *p != '/') p++;
        segs[nsegs] = start;
        seglens[nsegs] = (size_t)(p - start);
        nsegs++;
    }
    if (nsegs == 0) {
        snprintf(out, out_sz, "%s", path);
        return;
    }
    size_t pos = 0;
    out[0] = '\0';
    if (is_home) {
        append_str(out, out_sz, &pos, "~");
    }
    for (int i = 0; i < nsegs - 1; i++) {
        append_str(out, out_sz, &pos, "/");
        size_t take = 0;
        if (segs[i][0] == '.' && seglens[i] > 1) {
            size_t step = 0;
            es_utf8_cp_at(segs[i] + 1, seglens[i] - 1, &step);
            take = 1 + (step > 0 ? step : 1);
        } else {
            size_t step = 0;
            es_utf8_cp_at(segs[i], seglens[i], &step);
            take = step > 0 ? step : 1;
        }
        if (take > seglens[i]) {
            take = seglens[i];
        }
        if (pos + take + 1 < out_sz) {
            memcpy(out + pos, segs[i], take);
            pos += take;
            out[pos] = '\0';
        }
    }
    append_str(out, out_sz, &pos, "/");
    size_t last_len = seglens[nsegs - 1];
    if (pos + last_len + 1 < out_sz) {
        memcpy(out + pos, segs[nsegs - 1], last_len);
        pos += last_len;
        out[pos] = '\0';
    } else {
        size_t avail = out_sz - pos - 1;
        memcpy(out + pos, segs[nsegs - 1], avail);
        pos += avail;
        out[pos] = '\0';
    }
    if (es_utf8_vis_prefix(out, pos) <= max_cols) {
        return;
    }
    const char *prefix = is_home ? "~/…/" : (is_abs ? "/…/" : "…/");
    int pref_vis = es_utf8_vis_prefix(prefix, strlen(prefix));
    pos = 0;
    out[0] = '\0';
    append_str(out, out_sz, &pos, prefix);
    const char *last = segs[nsegs - 1];
    if (pref_vis + es_utf8_vis_prefix(last, last_len) <= max_cols) {
        if (pos + last_len + 1 < out_sz) {
            memcpy(out + pos, last, last_len);
            pos += last_len;
            out[pos] = '\0';
        }
        return;
    }
    int budget = max_cols - 1;
    if (budget < 1) {
        budget = 1;
    }
    size_t start_idx = last_len;
    int used = 0;
    while (start_idx > 0) {
        size_t prev = es_utf8_prev(last, start_idx);
        size_t step = 0;
        unsigned int cp = es_utf8_cp_at(last + prev, last_len - prev, &step);
        int w = es_cp_width(cp);
        if (used + w > budget) {
            break;
        }
        used += w;
        start_idx = prev;
    }
    pos = 0;
    out[0] = '\0';
    append_str(out, out_sz, &pos, "…");
    size_t tail_len = last_len - start_idx;
    if (pos + tail_len + 1 < out_sz) {
        memcpy(out + pos, last + start_idx, tail_len);
        pos += tail_len;
        out[pos] = '\0';
    }
}

static void format_prompt_str(const char *fmt, char *out, size_t out_sz) {
    char user[ES_MAX_NAME] = "user";
    char host[ES_MAX_NAME] = "host";
    char cwd[ES_MAX_PATH] = ".";
    char dir[ES_MAX_PATH] = ".";
    char git[128] = "";

    const char *env_user = getenv("USER");
    if (env_user && *env_user) {
        strncpy(user, env_user, sizeof(user) - 1);
    } else {
        struct passwd *pw = getpwuid(getuid());
        if (pw && pw->pw_name) {
            strncpy(user, pw->pw_name, sizeof(user) - 1);
        }
    }

    if (gethostname(host, sizeof(host) - 1) == 0) {
        char *dot = strchr(host, '.');
        if (dot) {
            *dot = '\0';
        }
    }

    if (!getcwd(cwd, sizeof(cwd))) {
        snprintf(cwd, sizeof(cwd), "?");
    }
    const char *home = getenv("HOME");
    if (home && *home && strncmp(cwd, home, strlen(home)) == 0) {
        size_t hlen = strlen(home);
        if (cwd[hlen] == '\0') {
            snprintf(dir, sizeof(dir), "~");
        } else if (cwd[hlen] == '/') {
            snprintf(dir, sizeof(dir), "~%s", cwd + hlen);
        } else {
            snprintf(dir, sizeof(dir), "%s", cwd);
        }
    } else {
        snprintf(dir, sizeof(dir), "%s", cwd);
    }

    {
        char short_dir[ES_MAX_PATH];
        int max_dir_cols = term_cols() / 2;
        if (max_dir_cols < 20) {
            max_dir_cols = 20;
        } else if (max_dir_cols > 45) {
            max_dir_cols = 45;
        }
        es_shorten_path(dir, short_dir, sizeof(short_dir), max_dir_cols);
        snprintf(dir, sizeof(dir), "%s", short_dir);
    }

    if (strstr(fmt, "{git")) {
        es_get_git_branch(git, sizeof(git));
    }

    size_t pos = 0;
    out[0] = '\0';

    for (size_t i = 0; fmt[i] && pos + 1 < out_sz;) {
        if (fmt[i] == '{') {
            size_t end_b = i + 1;
            while (fmt[end_b] && fmt[end_b] != '}') {
                end_b++;
            }
            if (fmt[end_b] == '}') {
                char spec[64];
                size_t slen = end_b - (i + 1);
                if (slen < sizeof(spec)) {
                    memcpy(spec, fmt + i + 1, slen);
                    spec[slen] = '\0';
                    char *colon = strchr(spec, ':');
                    const char *cname = NULL;
                    if (colon) {
                        *colon = '\0';
                        cname = colon + 1;
                    }
                    const char *col = NULL;
                    if (cname) {
                        if (strcmp(cname, "red") == 0) col = ES_COL_RED;
                        else if (strcmp(cname, "green") == 0) col = ES_COL_GREEN;
                        else if (strcmp(cname, "yellow") == 0) col = ES_COL_YELLOW;
                        else if (strcmp(cname, "blue") == 0) col = ES_COL_BLUE;
                        else if (strcmp(cname, "magenta") == 0) col = ES_COL_MAGENTA;
                        else if (strcmp(cname, "cyan") == 0) col = ES_COL_CYAN;
                        else if (strcmp(cname, "white") == 0) col = "\x1b[37m";
                        else if (strcmp(cname, "gray") == 0 || strcmp(cname, "grey") == 0) col = ES_COL_COMMENT;
                        else if (strcmp(cname, "bold") == 0) col = ES_COL_BOLD;
                        else if (strcmp(cname, "dim") == 0) col = "\x1b[2m";
                        else if (strcmp(cname, "normal") == 0 || strcmp(cname, "reset") == 0) col = ES_COL_RESET;
                    }
                    const char *val = NULL;
                    if (strcmp(spec, "user") == 0) val = user;
                    else if (strcmp(spec, "host") == 0) val = host;
                    else if (strcmp(spec, "dir") == 0) val = dir;
                    else if (strcmp(spec, "git") == 0) val = git[0] ? git : NULL;
                    else if (strcmp(spec, "sym") == 0) {
                        if (!col) {
                            col = (g_es.last_status == 0) ? ES_COL_PROMPT_OK : ES_COL_PROMPT_ERR;
                        }
                        val = (g_es.last_status == 0) ? ES_PROMPT_SYM : ES_PROMPT_SYM_ERR;
                    }
                    if (strcmp(spec, "user") == 0 || strcmp(spec, "host") == 0 ||
                        strcmp(spec, "dir") == 0 || strcmp(spec, "git") == 0 ||
                        strcmp(spec, "sym") == 0) {
                        if (val && val[0]) {
                            if (col) append_str(out, out_sz, &pos, col);
                            append_str(out, out_sz, &pos, val);
                            if (col) append_str(out, out_sz, &pos, ES_COL_RESET);
                        }
                        i = end_b + 1;
                        continue;
                    }
                }
            }
        }
        out[pos++] = fmt[i++];
        out[pos] = '\0';
    }
}

static void es_build_prompt(char *out, size_t out_sz) {
    const char *fmt = g_es.prompt_fmt[0] ? g_es.prompt_fmt : ES_DEFAULT_PROMPT;
    format_prompt_str(fmt, out, out_sz);
}

static void es_build_rprompt(char *out, size_t out_sz) {
    if (!g_es.rprompt_fmt[0]) {
        out[0] = '\0';
        return;
    }
    format_prompt_str(g_es.rprompt_fmt, out, out_sz);
}

static long es_stat_mtime_nsec(const struct stat *st) {
#if defined(__APPLE__)
    return (long)st->st_mtimespec.tv_nsec;
#else
    return (long)st->st_mtim.tv_nsec;
#endif
}

static void es_clear_watched(void) {
    for (int i = 0; i < g_es.watched_count; i++) {
        free(g_es.watched[i].path);
        g_es.watched[i].path = NULL;
    }
    g_es.watched_count = 0;
}

static void es_watch_file(const char *path, const struct stat *st) {
    if (!path || !*path || !st) {
        return;
    }
    long nsec = es_stat_mtime_nsec(st);
    for (int i = 0; i < g_es.watched_count; i++) {
        if (strcmp(g_es.watched[i].path, path) == 0) {
            g_es.watched[i].mtime = st->st_mtime;
            g_es.watched[i].mtime_nsec = nsec;
            g_es.watched[i].size = st->st_size;
            return;
        }
    }
    if (g_es.watched_count < ES_MAX_WATCHED) {
        g_es.watched[g_es.watched_count].path = strdup(path);
        g_es.watched[g_es.watched_count].mtime = st->st_mtime;
        g_es.watched[g_es.watched_count].mtime_nsec = nsec;
        g_es.watched[g_es.watched_count].size = st->st_size;
        g_es.watched_count++;
    }
}

static void es_record_config_stat(const struct stat *st) {
    g_es.config_mtime = st->st_mtime;
    g_es.config_mtime_nsec = es_stat_mtime_nsec(st);
    g_es.config_size = st->st_size;
}

static void es_clear_binds(void) {
    for (int i = 0; i < g_es.bind_count; i++) {
        free(g_es.binds[i].spec);
        free(g_es.binds[i].cmd);
        g_es.binds[i].spec = NULL;
        g_es.binds[i].cmd = NULL;
    }
    g_es.bind_count = 0;
}

static int es_canonical_key(int mods, int base) {
    mods &= 7;
    if (base >= 'A' && base <= 'Z') {
        mods |= ES_MOD_SHIFT;
        base = tolower(base);
    }
    if (mods == 0) {
        return base;
    }
    if (mods == ES_MOD_SHIFT && base == ES_KEY_TAB) {
        return ES_KEY_SHIFT_TAB;
    }
    if (mods == ES_MOD_CTRL && base == ES_KEY_ARROW_LEFT) {
        return ES_KEY_CTRL_LEFT;
    }
    if (mods == ES_MOD_CTRL && base == ES_KEY_ARROW_RIGHT) {
        return ES_KEY_CTRL_RIGHT;
    }
    if ((mods == ES_MOD_CTRL || mods == ES_MOD_ALT) && base == ES_KEY_BACKSPACE) {
        return ES_KEY_CTRL_BACKSPACE;
    }
    if (mods == ES_MOD_SHIFT && base >= 'a' && base <= 'z') {
        return toupper(base);
    }
    if (mods == ES_MOD_CTRL && base >= 'a' && base <= 'z') {
        return (base - 'a') + 1;
    }
    if (mods == ES_MOD_ALT && base >= 32 && base < 127) {
        return ES_KEY_ALT_BASE + base;
    }
    if (mods == (ES_MOD_ALT | ES_MOD_SHIFT) && base >= 'a' && base <= 'z') {
        return ES_KEY_ALT_BASE + toupper(base);
    }
    return ES_KEY_COMBO(mods, base);
}

static int es_parse_key_spec(const char *spec) {
    if (!spec || !*spec) {
        return -1;
    }
    int mods = 0;
    const char *p = spec;
    while (*p) {
        const char *sep = p;
        while (*sep && *sep != '-' && *sep != '+') {
            sep++;
        }
        if (*sep == '\0') {
            break;
        }
        if (sep == p) {
            break;
        }
        size_t tlen = (size_t)(sep - p);
        char tok[32];
        if (tlen >= sizeof(tok)) {
            return -1;
        }
        for (size_t i = 0; i < tlen; i++) {
            tok[i] = (char)tolower((unsigned char)p[i]);
        }
        tok[tlen] = '\0';
        if (strcmp(tok, "ctrl") == 0 || strcmp(tok, "control") == 0 || strcmp(tok, "c") == 0) {
            mods |= ES_MOD_CTRL;
        } else if (strcmp(tok, "alt") == 0 || strcmp(tok, "meta") == 0 || strcmp(tok, "m") == 0 || strcmp(tok, "a") == 0) {
            mods |= ES_MOD_ALT;
        } else if (strcmp(tok, "shift") == 0 || strcmp(tok, "s") == 0) {
            mods |= ES_MOD_SHIFT;
        } else {
            return -1;
        }
        p = sep + 1;
    }
    if (!*p) {
        return -1;
    }
    if (p[1] == '\0') {
        unsigned char ch = (unsigned char)p[0];
        if (ch >= 32 && ch < 127) {
            int base = (int)ch;
            if (ch >= 'A' && ch <= 'Z') {
                mods |= ES_MOD_SHIFT;
                base = tolower((int)ch);
            }
            return es_canonical_key(mods, base);
        }
        return -1;
    }
    char low[64];
    size_t n = 0;
    while (p[n] && n + 1 < sizeof(low)) {
        low[n] = (char)tolower((unsigned char)p[n]);
        n++;
    }
    low[n] = '\0';
    int base = -1;
    if (strcmp(low, "tab") == 0) base = ES_KEY_TAB;
    else if (strcmp(low, "enter") == 0 || strcmp(low, "return") == 0) base = ES_KEY_ENTER_CR;
    else if (strcmp(low, "esc") == 0 || strcmp(low, "escape") == 0) base = ES_KEY_ESC;
    else if (strcmp(low, "backspace") == 0 || strcmp(low, "bs") == 0) base = ES_KEY_BACKSPACE;
    else if (strcmp(low, "delete") == 0 || strcmp(low, "del") == 0) base = ES_KEY_DELETE;
    else if (strcmp(low, "home") == 0) base = ES_KEY_HOME;
    else if (strcmp(low, "end") == 0) base = ES_KEY_END;
    else if (strcmp(low, "up") == 0) base = ES_KEY_ARROW_UP;
    else if (strcmp(low, "down") == 0) base = ES_KEY_ARROW_DOWN;
    else if (strcmp(low, "left") == 0) base = ES_KEY_ARROW_LEFT;
    else if (strcmp(low, "right") == 0) base = ES_KEY_ARROW_RIGHT;
    else if (strcmp(low, "space") == 0) base = ' ';
    if (base < 0) {
        return -1;
    }
    return es_canonical_key(mods, base);
}

static void es_set_bind(const char *spec, const char *cmd) {
    int key = es_parse_key_spec(spec);
    if (key < 0) {
        return;
    }
    for (int i = 0; i < g_es.bind_count; i++) {
        if (g_es.binds[i].key == key) {
            free(g_es.binds[i].spec);
            free(g_es.binds[i].cmd);
            g_es.binds[i].spec = strdup(spec);
            g_es.binds[i].cmd = strdup(cmd ? cmd : "");
            return;
        }
    }
    if (g_es.bind_count < ES_MAX_BINDS) {
        g_es.binds[g_es.bind_count].key = key;
        g_es.binds[g_es.bind_count].spec = strdup(spec);
        g_es.binds[g_es.bind_count].cmd = strdup(cmd ? cmd : "");
        g_es.bind_count++;
    }
}

static void es_erase_bind(const char *spec) {
    int key = es_parse_key_spec(spec);
    if (key < 0) {
        return;
    }
    for (int i = 0; i < g_es.bind_count; i++) {
        if (g_es.binds[i].key == key) {
            free(g_es.binds[i].spec);
            free(g_es.binds[i].cmd);
            memmove(&g_es.binds[i], &g_es.binds[i + 1], sizeof(es_bind) * (size_t)(g_es.bind_count - i - 1));
            g_es.bind_count--;
            return;
        }
    }
}

static const char *es_find_bind(int key) {
    for (int i = 0; i < g_es.bind_count; i++) {
        if (g_es.binds[i].key == key) {
            return g_es.binds[i].cmd;
        }
    }
    return NULL;
}

static void es_apply_binds(void) {
    char *fish_body = es_get_func("fish_user_key_bindings");
    char *es_body = es_get_func("binds");
    if (!fish_body && !es_body) {
        return;
    }
    es_clear_binds();
    int saved_status = g_es.last_status;
    int saved_reload = g_es.reloading_config;
    g_es.reloading_config = 1;
    if (fish_body) {
        run_function(fish_body, 0, NULL);
    }
    if (es_body) {
        run_function(es_body, 0, NULL);
    }
    g_es.reloading_config = saved_reload;
    g_es.last_status = saved_status;
}

static void es_load_config(void) {
    ensure_dirs();
    struct stat st;
    if (stat(g_es.config_path, &st) != 0) {
        es_create_default_config();
    }
    if (stat(g_es.config_path, &st) == 0) {
        es_record_config_stat(&st);
        es_clear_watched();
        es_watch_file(g_es.config_path, &st);
        g_es.tracking_config = 1;
        es_exec_script(g_es.config_path);
        g_es.tracking_config = 0;
        es_apply_binds();
        es_trim_heap();
    }
}

static int es_maybe_reload_config(void) {
    if (!g_es.config_path || !g_es.config_path[0]) {
        return 0;
    }
    struct stat st;
    int changed = 0;
    if (g_es.watched_count == 0) {
        if (stat(g_es.config_path, &st) != 0) {
            return 0;
        }
        long nsec = es_stat_mtime_nsec(&st);
        if (st.st_mtime != g_es.config_mtime || nsec != g_es.config_mtime_nsec || st.st_size != g_es.config_size) {
            changed = 1;
        }
    } else {
        for (int i = 0; i < g_es.watched_count; i++) {
            if (stat(g_es.watched[i].path, &st) != 0) {
                changed = 1;
                break;
            }
            long nsec = es_stat_mtime_nsec(&st);
            if (st.st_mtime != g_es.watched[i].mtime || nsec != g_es.watched[i].mtime_nsec || st.st_size != g_es.watched[i].size) {
                changed = 1;
                break;
            }
        }
    }
    if (changed) {
        int saved_status = g_es.last_status;
        es_clear_watched();
        if (stat(g_es.config_path, &st) == 0) {
            es_record_config_stat(&st);
            es_watch_file(g_es.config_path, &st);
        }
        g_es.tracking_config = 1;
        g_es.reloading_config = 1;
        es_exec_script(g_es.config_path);
        es_apply_binds();
        g_es.reloading_config = 0;
        g_es.tracking_config = 0;
        g_es.last_status = saved_status;
        es_trim_heap();
        return 1;
    }
    return 0;
}

static void disable_raw(void) {
    if (raw_active) {
        if (ES_ENABLE_BRACKETED_PASTE) {
            const char *off = "\x1b[?2004l";
            ssize_t w = write(STDOUT_FILENO, off, strlen(off));
            (void)w;
        }
        struct termios cooked = orig_termios;
        cooked.c_oflag |= (unsigned)(OPOST | ONLCR);
        cooked.c_lflag |= (unsigned)(ECHOE | ECHOK);
#ifdef IUTF8
        cooked.c_iflag |= (unsigned)IUTF8;
#endif
        tcsetattr(STDIN_FILENO, TCSADRAIN, &cooked);
        raw_active = 0;
    }
}

static int enable_raw(void) {
    if (!isatty(STDIN_FILENO)) {
        return -1;
    }
    if (tcgetattr(STDIN_FILENO, &orig_termios) == -1) {
        return -1;
    }
    struct termios raw = orig_termios;
    raw.c_iflag &= ~(unsigned)(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag |= (unsigned)(OPOST | ONLCR);
    raw.c_cflag |= (unsigned)(CS8);
    raw.c_lflag &= ~(unsigned)(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSADRAIN, &raw) == -1) {
        return -1;
    }
    raw_active = 1;
    if (ES_ENABLE_BRACKETED_PASTE) {
        const char *on = "\x1b[?2004h";
        ssize_t w = write(STDOUT_FILENO, on, strlen(on));
        (void)w;
    }
    return 0;
}

static int term_cols(void) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0) {
        return ws.ws_col;
    }
    return ES_DEFAULT_TERM_COLS;
}

static int es_cp_width(unsigned int cp) {
    if (cp == 0) return 0;
    if ((cp >= 0x0300 && cp <= 0x036F) || (cp >= 0xFE00 && cp <= 0xFE0F) || cp == 0x200D) return 0;
    if ((cp >= 0x1100 && cp <= 0x115F) ||
        (cp >= 0x2329 && cp <= 0x232A) ||
        (cp >= 0x2E80 && cp <= 0x303E) ||
        (cp >= 0x3040 && cp <= 0xA4CF) ||
        (cp >= 0xAC00 && cp <= 0xD7A3) ||
        (cp >= 0xF900 && cp <= 0xFAFF) ||
        (cp >= 0xFE10 && cp <= 0xFE19) ||
        (cp >= 0xFE30 && cp <= 0xFE6F) ||
        (cp >= 0xFF01 && cp <= 0xFF60) ||
        (cp >= 0xFFE0 && cp <= 0xFFE6) ||
        (cp >= 0x1F300 && cp <= 0x1FAFF) ||
        (cp >= 0x20000 && cp <= 0x2FFFD) ||
        (cp >= 0x30000 && cp <= 0x3FFFD)) {
        return 2;
    }
    return 1;
}

static unsigned int es_utf8_cp_at(const char *s, size_t max_len, size_t *step) {
    if (max_len == 0 || !s || !*s) {
        *step = 0;
        return 0;
    }
    unsigned char c = (unsigned char)s[0];
    if (c < 0x80) {
        *step = 1;
        return c;
    }
    if ((c & 0xE0) == 0xC0 && max_len >= 2) {
        *step = 2;
        return ((unsigned int)(c & 0x1F) << 6) | (unsigned int)((unsigned char)s[1] & 0x3F);
    }
    if ((c & 0xF0) == 0xE0 && max_len >= 3) {
        *step = 3;
        return ((unsigned int)(c & 0x0F) << 12) |
               ((unsigned int)((unsigned char)s[1] & 0x3F) << 6) |
               (unsigned int)((unsigned char)s[2] & 0x3F);
    }
    if ((c & 0xF8) == 0xF0 && max_len >= 4) {
        *step = 4;
        return ((unsigned int)(c & 0x07) << 18) |
               ((unsigned int)((unsigned char)s[1] & 0x3F) << 12) |
               ((unsigned int)((unsigned char)s[2] & 0x3F) << 6) |
               (unsigned int)((unsigned char)s[3] & 0x3F);
    }
    *step = 1;
    return c;
}

static int visible_len(const char *s) {
    int len = 0;
    int in_esc = 0;
    size_t slen = strlen(s);
    for (size_t i = 0; i < slen; ) {
        unsigned char c = (unsigned char)s[i];
        if (in_esc) {
            if (c == 'm' || isalpha(c)) in_esc = 0;
            i++;
            continue;
        }
        if (c == ES_KEY_ESC && i + 1 < slen && s[i + 1] == '[') {
            in_esc = 1;
            i += 2;
            continue;
        }
        size_t step = 0;
        unsigned int cp = es_utf8_cp_at(s + i, slen - i, &step);
        if (step == 0) break;
        len += es_cp_width(cp);
        i += step;
    }
    return len;
}

static int g_unget_byte = -1;

static int read_byte_raw(unsigned char *c) {
    if (g_unget_byte >= 0) {
        *c = (unsigned char)g_unget_byte;
        g_unget_byte = -1;
        return 1;
    }
    while (1) {
        ssize_t n = read(STDIN_FILENO, c, 1);
        if (n == 1) {
            return 1;
        }
        if (n == 0) {
            return 0;
        }
        if (errno == EINTR) {
            continue;
        }
        return -1;
    }
}

static int read_byte_timeout(unsigned char *c, int timeout_ms) {
    if (g_unget_byte >= 0) {
        *c = (unsigned char)g_unget_byte;
        g_unget_byte = -1;
        return 1;
    }
    struct pollfd pfd;
    pfd.fd = STDIN_FILENO;
    pfd.events = POLLIN;
    while (1) {
        int pr = poll(&pfd, 1, timeout_ms);
        if (pr == 0) {
            return 0;
        }
        if (pr < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        }
        if (pfd.revents & (POLLIN | POLLHUP | POLLERR)) {
            return read_byte_raw(c);
        }
        return 0;
    }
}

static int is_word_ch(unsigned char c) {
    return isalnum(c) || c >= 0x80;
}

static int read_key(void) {
    unsigned char c = 0;
    if (read_byte_raw(&c) <= 0) {
        return -1;
    }
    if (c != ES_KEY_ESC) {
        return c;
    }
    unsigned char seq[32];
    if (read_byte_timeout(&seq[0], 50) <= 0) {
        return ES_KEY_ESC;
    }
    if (seq[0] == ES_KEY_ESC) {
        g_unget_byte = seq[0];
        return ES_KEY_ESC;
    }
    if (seq[0] == '[') {
        size_t n = 0;
        while (n + 1 < sizeof(seq)) {
            unsigned char ch = 0;
            if (read_byte_timeout(&ch, 50) <= 0) {
                return ES_KEY_ESC;
            }
            seq[n++] = ch;
            if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '~') {
                break;
            }
        }
        seq[n] = '\0';
        if (n == 1) {
            switch (seq[0]) {
                case 'A': return ES_KEY_ARROW_UP;
                case 'B': return ES_KEY_ARROW_DOWN;
                case 'C': return ES_KEY_ARROW_RIGHT;
                case 'D': return ES_KEY_ARROW_LEFT;
                case 'H': return ES_KEY_HOME;
                case 'F': return ES_KEY_END;
                case 'Z': return ES_KEY_SHIFT_TAB;
            }
        } else if (strcmp((char *)seq, "1~") == 0 || strcmp((char *)seq, "7~") == 0) {
            return ES_KEY_HOME;
        } else if (strcmp((char *)seq, "4~") == 0 || strcmp((char *)seq, "8~") == 0) {
            return ES_KEY_END;
        } else if (strcmp((char *)seq, "3~") == 0) {
            return ES_KEY_DELETE;
        } else if (strcmp((char *)seq, "200~") == 0) {
            return ES_KEY_PASTE_START;
        } else if (strcmp((char *)seq, "201~") == 0) {
            return ES_KEY_PASTE_END;
        } else if (strcmp((char *)seq, "1;5D") == 0 || strcmp((char *)seq, "5D") == 0) {
            return ES_KEY_CTRL_LEFT;
        } else if (strcmp((char *)seq, "1;5C") == 0 || strcmp((char *)seq, "5C") == 0) {
            return ES_KEY_CTRL_RIGHT;
        } else if (strcmp((char *)seq, "127;5u") == 0 || strcmp((char *)seq, "8;5u") == 0 ||
                   strcmp((char *)seq, "27;5;127~") == 0 || strcmp((char *)seq, "27;5;8~") == 0) {
            return ES_KEY_CTRL_BACKSPACE;
        } else if (strcmp((char *)seq, "1;2Z") == 0 || strcmp((char *)seq, "9;2u") == 0 ||
                   strcmp((char *)seq, "9;2:1u") == 0 || strcmp((char *)seq, "27;2;9~") == 0) {
            return ES_KEY_SHIFT_TAB;
        } else if (n > 1 && seq[n - 1] == 'u') {
            int cp = 0, mod = 1;
            if (sscanf((char *)seq, "%d;%d", &cp, &mod) == 2 && mod > 1) {
                int mods = mod - 1;
                int base = cp;
                if (cp == 9) base = ES_KEY_TAB;
                else if (cp == 13) base = ES_KEY_ENTER_CR;
                else if (cp == 27) base = ES_KEY_ESC;
                else if (cp == 127 || cp == 8) base = ES_KEY_BACKSPACE;
                if (base >= 1 && base < 0xFFF) {
                    return es_canonical_key(mods, base);
                }
            }
        } else if (n > 1 && seq[n - 1] == '~') {
            int k1 = 0, mod = 1, cp = 0;
            if (sscanf((char *)seq, "27;%d;%d~", &mod, &cp) == 2 && mod > 1) {
                int mods = mod - 1;
                int base = cp;
                if (cp == 9) base = ES_KEY_TAB;
                else if (cp == 13) base = ES_KEY_ENTER_CR;
                else if (cp == 27) base = ES_KEY_ESC;
                else if (cp == 127 || cp == 8) base = ES_KEY_BACKSPACE;
                if (base >= 1 && base < 0xFFF) {
                    return es_canonical_key(mods, base);
                }
            } else if (sscanf((char *)seq, "%d;%d~", &k1, &mod) == 2 && mod > 1) {
                int base = -1;
                if (k1 == 3) base = ES_KEY_DELETE;
                else if (k1 == 1 || k1 == 7) base = ES_KEY_HOME;
                else if (k1 == 4 || k1 == 8) base = ES_KEY_END;
                if (base > 0) {
                    return es_canonical_key(mod - 1, base);
                }
            }
        } else if (n > 1) {
            int p1 = 0, mod = 1;
            char final_ch = (char)seq[n - 1];
            if (sscanf((char *)seq, "%d;%d", &p1, &mod) == 2 && p1 == 1 && mod > 1) {
                int base = -1;
                if (final_ch == 'A') base = ES_KEY_ARROW_UP;
                else if (final_ch == 'B') base = ES_KEY_ARROW_DOWN;
                else if (final_ch == 'C') base = ES_KEY_ARROW_RIGHT;
                else if (final_ch == 'D') base = ES_KEY_ARROW_LEFT;
                else if (final_ch == 'H') base = ES_KEY_HOME;
                else if (final_ch == 'F') base = ES_KEY_END;
                else if (final_ch == 'Z') base = ES_KEY_TAB;
                if (base > 0) {
                    return es_canonical_key(mod - 1, base);
                }
            }
        }
    } else if (seq[0] == 'O') {
        if (read_byte_timeout(&seq[1], 50) <= 0) {
            return ES_KEY_ESC;
        }
        switch (seq[1]) {
            case 'H': return ES_KEY_HOME;
            case 'F': return ES_KEY_END;
        }
    } else if (seq[0] == ES_KEY_BACKSPACE || seq[0] == ES_KEY_CTRL_H) {
        return ES_KEY_CTRL_BACKSPACE;
    } else if (seq[0] >= 1 && seq[0] <= 26 && seq[0] != ES_KEY_TAB && seq[0] != ES_KEY_ENTER_LF && seq[0] != ES_KEY_ENTER_CR) {
        return es_canonical_key(ES_MOD_CTRL | ES_MOD_ALT, 'a' + seq[0] - 1);
    } else if (seq[0] < 32) {
        g_unget_byte = seq[0];
        return ES_KEY_ESC;
    } else if (seq[0] >= 32 && seq[0] < 127) {
        if (seq[0] >= 'A' && seq[0] <= 'Z') {
            return es_canonical_key(ES_MOD_ALT | ES_MOD_SHIFT, tolower((int)seq[0]));
        }
        return ES_KEY_ALT_BASE + seq[0];
    }
    return ES_KEY_ESC;
}

static int find_bin_suggestion_ex(const char *prefix, size_t len, char *out, size_t out_sz, char *out_rep, size_t rep_sz) {
    if (len == 0 || strchr(prefix, ' ') || strchr(prefix, '\t') || strchr(prefix, '/')) {
        return 0;
    }
    for (int i = 0; i < g_es.alias_count; i++) {
        if (es_smart_prefix(g_es.aliases[i].name, prefix, len) && strlen(g_es.aliases[i].name) > len) {
            snprintf(out, out_sz, "%s", g_es.aliases[i].name + len);
            if (out_rep && rep_sz > 0) snprintf(out_rep, rep_sz, "%s", g_es.aliases[i].name);
            return 1;
        }
    }
    for (int i = 0; i < g_es.func_count; i++) {
        if (es_smart_prefix(g_es.funcs[i].name, prefix, len) && strlen(g_es.funcs[i].name) > len) {
            snprintf(out, out_sz, "%s", g_es.funcs[i].name + len);
            if (out_rep && rep_sz > 0) snprintf(out_rep, rep_sz, "%s", g_es.funcs[i].name);
            return 1;
        }
    }
    for (int i = 0; k_builtins[i]; i++) {
        if (es_smart_prefix(k_builtins[i], prefix, len) && strlen(k_builtins[i]) > len) {
            snprintf(out, out_sz, "%s", k_builtins[i] + len);
            if (out_rep && rep_sz > 0) snprintf(out_rep, rep_sz, "%s", k_builtins[i]);
            return 1;
        }
    }
    const char *path = getenv("PATH");
    if (!path) {
        return 0;
    }
    char dir[ES_MAX_PATH];
    const char *p = path;
    while (*p) {
        const char *colon = strchr(p, ':');
        size_t dlen = colon ? (size_t)(colon - p) : strlen(p);
        if (dlen > 0 && dlen < sizeof(dir)) {
            memcpy(dir, p, dlen);
            dir[dlen] = '\0';
            DIR *d = opendir(dir);
            if (d) {
                struct dirent *de;
                while ((de = readdir(d))) {
                    size_t nlen = strlen(de->d_name);
                    if (de->d_name[0] != '.' && es_smart_prefix(de->d_name, prefix, len) && nlen > len) {
                        char full[ES_MAX_PATH];
                        struct stat st;
                        if (dlen + nlen + 2 <= sizeof(full)) {
                            memcpy(full, dir, dlen);
                            full[dlen] = '/';
                            memcpy(full + dlen + 1, de->d_name, nlen + 1);
                            if (stat(full, &st) == 0 && !S_ISDIR(st.st_mode) && access(full, X_OK) == 0) {
                                snprintf(out, out_sz, "%s", de->d_name + len);
                                if (out_rep && rep_sz > 0) snprintf(out_rep, rep_sz, "%s", de->d_name);
                                closedir(d);
                                return 1;
                            }
                        }
                    }
                }
                closedir(d);
            }
        }
        if (!colon) break;
        p = colon + 1;
    }
    return 0;
}

static int find_bin_suggestion(const char *prefix, size_t len, char *out, size_t out_sz) {
    return find_bin_suggestion_ex(prefix, len, out, out_sz, NULL, 0);
}

#define ES_ARG_FILES 0
#define ES_ARG_DIRS 1
#define ES_ARG_NONE 2
#define ES_ARG_SUBCMD 3

static const char *const k_sub_git[] = {
    "status", "add", "commit", "push", "pull", "fetch", "checkout", "switch",
    "branch", "merge", "rebase", "log", "diff", "show", "clone", "init",
    "stash", "reset", "restore", "tag", "remote", NULL
};
static const char *const k_sub_pac[] = {
    "-S", "-Syu", "-Syyu", "-Ss", "-Si", "-R", "-Rs", "-Rns",
    "-Q", "-Qs", "-Qi", "-Qe", "-Ql", "-U", NULL
};
static const char *const k_sub_sys[] = {
    "status", "start", "stop", "restart", "reload", "enable", "disable",
    "is-active", "list-units", "daemon-reload", NULL
};
static const char *const k_sub_dkr[] = {
    "ps", "images", "run", "exec", "build", "pull", "push", "stop",
    "start", "restart", "rm", "rmi", "logs", "compose", NULL
};
static const char *const k_sub_cargo[] = {
    "build", "run", "test", "check", "clean", "update", "add",
    "remove", "clippy", "fmt", NULL
};

static const char *const *es_cmd_subcmds(const char *cmd) {
    if (strcasecmp(cmd, "git") == 0) return k_sub_git;
    if (strcasecmp(cmd, "pacman") == 0 || strcasecmp(cmd, "paru") == 0 || strcasecmp(cmd, "yay") == 0) return k_sub_pac;
    if (strcasecmp(cmd, "systemctl") == 0) return k_sub_sys;
    if (strcasecmp(cmd, "docker") == 0 || strcasecmp(cmd, "podman") == 0) return k_sub_dkr;
    if (strcasecmp(cmd, "cargo") == 0) return k_sub_cargo;
    return NULL;
}

static int es_cmd_arg_mode(const char *cmd, int arg_idx) {
    if (!cmd || !cmd[0]) return ES_ARG_FILES;
    if (strcasecmp(cmd, "cd") == 0 || strcasecmp(cmd, "z") == 0 ||
        strcasecmp(cmd, "__zoxide_z") == 0 || strcasecmp(cmd, "pushd") == 0 ||
        strcasecmp(cmd, "rmdir") == 0 || strcasecmp(cmd, "mkdir") == 0 ||
        strcasecmp(cmd, "tree") == 0 || strcasecmp(cmd, "lsd") == 0) {
        return ES_ARG_DIRS;
    }
    if (strcasecmp(cmd, "echo") == 0 || strcasecmp(cmd, "printf") == 0 ||
        strcasecmp(cmd, "sleep") == 0 || strcasecmp(cmd, "kill") == 0 ||
        strcasecmp(cmd, "pkill") == 0 || strcasecmp(cmd, "killall") == 0 ||
        strcasecmp(cmd, "export") == 0 || strcasecmp(cmd, "unset") == 0 ||
        strcasecmp(cmd, "alias") == 0 || strcasecmp(cmd, "unalias") == 0 ||
        strcasecmp(cmd, "history") == 0 || strcasecmp(cmd, "help") == 0) {
        return ES_ARG_NONE;
    }
    if (arg_idx == 1 && es_cmd_subcmds(cmd) != NULL) {
        return ES_ARG_SUBCMD;
    }
    return ES_ARG_FILES;
}

static int es_count_arg_index(const char *buf, size_t cmd_end, size_t wstart) {
    int idx = 1;
    size_t i = cmd_end;
    while (i < wstart) {
        while (i < wstart && (buf[i] == ' ' || buf[i] == '\t')) i++;
        if (i >= wstart) break;
        idx++;
        while (i < wstart && buf[i] != ' ' && buf[i] != '\t') i++;
    }
    return idx;
}

static int find_arg_suggestion_ex(const char *buf, size_t len, char *out, size_t out_sz, char *out_rep, size_t rep_sz, size_t *out_rep_start) {
    size_t cmd_start = 0;
    while (cmd_start < len && (buf[cmd_start] == ' ' || buf[cmd_start] == '\t')) {
        cmd_start++;
    }
    size_t cmd_end = cmd_start;
    while (cmd_end < len && buf[cmd_end] != ' ' && buf[cmd_end] != '\t') {
        cmd_end++;
    }
    if (cmd_end >= len) {
        return 0;
    }
    size_t wstart = len;
    while (wstart > cmd_end && buf[wstart - 1] != ' ' && buf[wstart - 1] != '\t') {
        wstart--;
    }
    size_t wlen = len - wstart;
    if (wlen == 0 || wlen >= ES_MAX_PATH) {
        return 0;
    }
    char word[ES_MAX_PATH];
    memcpy(word, buf + wstart, wlen);
    word[wlen] = '\0';

    char first[ES_MAX_NAME];
    size_t flen = cmd_end - cmd_start;
    if (flen >= sizeof(first)) {
        flen = sizeof(first) - 1;
    }
    memcpy(first, buf + cmd_start, flen);
    first[flen] = '\0';
    int arg_idx = es_count_arg_index(buf, cmd_end, wstart);
    int arg_mode = es_cmd_arg_mode(first, arg_idx);
    if (arg_mode == ES_ARG_NONE) {
        return 0;
    }
    if (arg_mode == ES_ARG_SUBCMD && !strchr(word, '/')) {
        const char *const *subs = es_cmd_subcmds(first);
        if (subs) {
            int best_rank = 0;
            const char *best_sub = NULL;
            for (int i = 0; subs[i]; i++) {
                int r = es_match_rank(subs[i], word, wlen);
                if (r > 0 && (best_rank == 0 || r < best_rank)) {
                    best_rank = r;
                    best_sub = subs[i];
                }
            }
            if (best_sub && strlen(best_sub) > wlen) {
                if (es_smart_prefix(best_sub, word, wlen)) {
                    snprintf(out, out_sz, "%s", best_sub + wlen);
                } else {
                    snprintf(out, out_sz, " -> %s", best_sub);
                }
                if (out_rep && rep_sz > 0) snprintf(out_rep, rep_sz, "%s", best_sub);
                if (out_rep_start) *out_rep_start = wstart;
                return 1;
            }
        }
    }
    int only_dirs = (arg_mode == ES_ARG_DIRS);

    char dpath[ES_MAX_PATH] = ".";
    const char *base = word;
    const char *slash = strrchr(word, '/');
    if (slash) {
        size_t dlen = (size_t)(slash - word);
        if (dlen == 0) {
            strcpy(dpath, "/");
        } else {
            char disp_dir[ES_MAX_PATH];
            if (dlen >= sizeof(disp_dir)) {
                return 0;
            }
            memcpy(disp_dir, word, dlen);
            disp_dir[dlen] = '\0';
            if (disp_dir[0] == '~' && (disp_dir[1] == '\0' || disp_dir[1] == '/')) {
                const char *home = getenv("HOME");
                if (home) {
                    snprintf(dpath, sizeof(dpath), "%s%s", home, disp_dir + 1);
                } else {
                    snprintf(dpath, sizeof(dpath), "%s", disp_dir);
                }
            } else {
                snprintf(dpath, sizeof(dpath), "%s", disp_dir);
            }
        }
        base = slash + 1;
    }
    size_t blen = strlen(base);
    if (blen > 0) {
        int found_val = 0;
        if (es_probe_query('S', only_dirs, word, &found_val, out, out_sz, out_rep, rep_sz) && found_val && out[0]) {
            if (out_rep_start) {
                *out_rep_start = slash ? (wstart + (size_t)(slash - word) + 1) : wstart;
            }
            return 1;
        }
    }
    if (only_dirs && !slash && wlen > 0) {
        long now = (long)time(NULL);
        double best_rank = -1.0;
        const char *best_base = NULL;
        char cwd[ES_MAX_PATH] = "";
        if (!getcwd(cwd, sizeof(cwd))) {
            cwd[0] = '\0';
        }
        for (int i = 0; i < g_es.dir_count; i++) {
            es_dir_entry *e = &g_es.dirs[i];
            if (strcmp(e->path, cwd) == 0) {
                continue;
            }
            const char *dbase = es_path_basename(e->path);
            if (!*dbase || !es_smart_prefix(dbase, word, wlen) || strlen(dbase) <= wlen) {
                continue;
            }
            int cls = 0;
            if (!es_probe_query('C', 1, e->path, &cls, NULL, 0, NULL, 0) || cls != 1) {
                continue;
            }
            long age = now - e->last_ts;
            double recency = age < 3600 ? 4.0 : (age < 86400 ? 2.0 : (age < 604800 ? 1.5 : 1.0));
            double rank = (double)e->score * recency;
            if (rank > best_rank) {
                best_rank = rank;
                best_base = dbase;
            }
        }
        if (best_base) {
            snprintf(out, out_sz, "%s", best_base + wlen);
            if (out_rep && rep_sz > 0) snprintf(out_rep, rep_sz, "%s", best_base);
            if (out_rep_start) *out_rep_start = wstart;
            return 1;
        }
    }
    return 0;
}

static int es_cmd_exists(const char *cmd) {
    if (!cmd || !cmd[0]) {
        return 0;
    }
    if (es_is_builtin(cmd) || is_keyword_word(cmd)) {
        return 1;
    }
    if (es_get_alias(cmd) != NULL || es_get_func(cmd) != NULL) {
        return 1;
    }
    if (strchr(cmd, '/')) {
        if (g_es.interactive) {
            int xok = 0;
            if (es_probe_query('X', 0, cmd, &xok, NULL, 0, NULL, 0)) {
                return xok;
            }
            return 1;
        }
        char path[ES_MAX_PATH];
        if (cmd[0] == '~' && (cmd[1] == '\0' || cmd[1] == '/')) {
            const char *home = getenv("HOME");
            if (home) {
                snprintf(path, sizeof(path), "%s%s", home, cmd + 1);
            } else {
                snprintf(path, sizeof(path), "%s", cmd);
            }
        } else {
            snprintf(path, sizeof(path), "%s", cmd);
        }
        struct stat st;
        if (stat(path, &st) != 0) {
            return 0;
        }
        if (S_ISDIR(st.st_mode)) {
            return 1;
        }
        return access(path, X_OK) == 0;
    }
    return es_is_in_path(cmd);
}

static int es_history_token_unescape(const char *src, char *dst, size_t dst_sz, const char **next_p, int *has_dynamic) {
    const char *p = src;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p == '\0' || is_operator_char(*p)) {
        if (next_p) *next_p = p;
        if (dst_sz > 0) dst[0] = '\0';
        return 0;
    }
    size_t di = 0;
    int dyn = 0;
    int in_sq = 0;
    int in_dq = 0;
    while (*p) {
        char c = *p;
        if (in_sq) {
            if (c == '\'') {
                in_sq = 0;
            } else if (di + 1 < dst_sz) {
                dst[di++] = c;
            }
            p++;
            continue;
        }
        if (in_dq) {
            if (c == '"') {
                in_dq = 0;
                p++;
                continue;
            }
            if (c == '\\' && p[1]) {
                p++;
                if (di + 1 < dst_sz) dst[di++] = *p;
                p++;
                continue;
            }
            if (c == '$' || c == '`') dyn = 1;
            if (di + 1 < dst_sz) dst[di++] = c;
            p++;
            continue;
        }
        if (c == ' ' || c == '\t' || is_operator_char(c)) {
            break;
        }
        if (c == '\'') {
            in_sq = 1;
            p++;
            continue;
        }
        if (c == '"') {
            in_dq = 1;
            p++;
            continue;
        }
        if (c == '\\' && p[1]) {
            p++;
            if (di + 1 < dst_sz) dst[di++] = *p;
            p++;
            continue;
        }
        if (c == '$' || c == '`' || c == '*' || c == '?' || c == '[' || c == ']') {
            dyn = 1;
        }
        if (di + 1 < dst_sz) dst[di++] = c;
        p++;
    }
    if (dst_sz > 0) dst[di] = '\0';
    if (next_p) *next_p = p;
    if (has_dynamic) *has_dynamic = dyn;
    return 1;
}

static int es_cmd_checks_arg_paths(const char *cmd, int arg_mode) {
    if (arg_mode == ES_ARG_NONE || arg_mode == ES_ARG_SUBCMD) {
        return 0;
    }
    if (strcasecmp(cmd, "mkdir") == 0) {
        return 0;
    }
    if (arg_mode == ES_ARG_DIRS) {
        return 1;
    }
    static const char *const k_file_cmds[] = {
        "cat", "bat", "less", "more", "head", "tail", "nl", "tac",
        "vd", "mpv", "vlc", "ffplay", "mplayer", "feh", "imv", "sxiv",
        "nsxiv", "zathura", "evince", "okular", "xdg-open", "open",
        "ls", "stat", "file", "du", "rm", "cp", "mv", "ln", "chmod",
        "chown", "nvim", "vim", "vi", "nano", "emacs", "code", "hx",
        "helix", "micro", "subl", "source", ".", "unzip", "unrar", "7z",
        "tar", "gzip", "gunzip", "xz", "bzip2", "zstd", "md5sum",
        "sha256sum", "wc", "sort", "uniq", "diff", NULL
    };
    for (int i = 0; k_file_cmds[i]; i++) {
        if (strcasecmp(cmd, k_file_cmds[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

static int es_history_entry_valid_here(const char *entry) {
    if (!entry || !entry[0]) {
        return 0;
    }
    const char *p = entry;
    char tok[ES_MAX_PATH];
    int dyn = 0;
    char cmd[ES_MAX_PATH];
    cmd[0] = '\0';
    while (es_history_token_unescape(p, tok, sizeof(tok), &p, &dyn)) {
        if (!tok[0]) {
            continue;
        }
        const char *eq = strchr(tok, '=');
        if (eq && eq != tok && !strchr(tok, '/')) {
            continue;
        }
        snprintf(cmd, sizeof(cmd), "%s", tok);
        break;
    }
    if (!cmd[0]) {
        return 0;
    }
    if (!es_cmd_exists(cmd)) {
        return 0;
    }
    int arg_mode = es_cmd_arg_mode(cmd, 1);
    int check_all = es_cmd_checks_arg_paths(cmd, arg_mode);
    while (es_history_token_unescape(p, tok, sizeof(tok), &p, &dyn)) {
        if (!tok[0] || tok[0] == '-' || dyn) {
            continue;
        }
        if (strcmp(tok, ".") == 0 || strcmp(tok, "..") == 0 || strcmp(tok, "~") == 0) {
            continue;
        }
        if (strstr(tok, "://") != NULL) {
            continue;
        }
        int explicit_path = (tok[0] == '/') ||
                            (tok[0] == '.' && (tok[1] == '/' || (tok[1] == '.' && tok[2] == '/'))) ||
                            (tok[0] == '~' && tok[1] == '/');
        int look_path = explicit_path ||
                        (check_all && ((arg_mode == ES_ARG_DIRS) || (strchr(tok, '/') != NULL) || (strchr(tok, '.') != NULL)));
        if (!look_path) {
            continue;
        }
        if (g_es.interactive) {
            int pcls = 0;
            int dirs_only = (arg_mode == ES_ARG_DIRS);
            if (es_probe_query('C', dirs_only, tok, &pcls, NULL, 0, NULL, 0)) {
                if (dirs_only ? (pcls != 1) : (pcls != 1 && pcls != 2)) {
                    return 0;
                }
            }
            continue;
        }
        char path[ES_MAX_PATH];
        if (tok[0] == '~' && (tok[1] == '\0' || tok[1] == '/')) {
            const char *home = getenv("HOME");
            if (home) {
                snprintf(path, sizeof(path), "%s%s", home, tok + 1);
            } else {
                snprintf(path, sizeof(path), "%s", tok);
            }
        } else {
            snprintf(path, sizeof(path), "%s", tok);
        }
        struct stat st;
        if (stat(path, &st) != 0) {
            return 0;
        }
        if (arg_mode == ES_ARG_DIRS && !S_ISDIR(st.st_mode)) {
            return 0;
        }
    }
    return 1;
}

static int find_suggestion_ex(const char *buf, size_t len, char *out, size_t out_sz, char *out_rep, size_t rep_sz, size_t *out_rep_start) {
    out[0] = '\0';
    if (out_rep && rep_sz > 0) out_rep[0] = '\0';
    if (out_rep_start) *out_rep_start = len;
    if (!g_es.autosuggest_enabled || len == 0) {
        return 0;
    }
    char cwd[ES_MAX_PATH];
    if (!getcwd(cwd, sizeof(cwd))) {
        cwd[0] = '\0';
    }
    es_maybe_sync_history();
    if (cwd[0]) {
        int best_idx = -1;
        long best_ts = -1;
        for (int i = g_es.history_count - 1; i >= 0; i--) {
            if (!g_es.hist_cwd[i] || !es_cwd_eq(g_es.hist_cwd[i], cwd)) {
                continue;
            }
            if (es_smart_prefix(g_es.history[i], buf, len) && strlen(g_es.history[i]) > len &&
                es_history_entry_valid_here(g_es.history[i])) {
                if (best_idx < 0 || g_es.hist_ts[i] > best_ts) {
                    best_idx = i;
                    best_ts = g_es.hist_ts[i];
                }
            }
        }
        if (best_idx >= 0) {
            snprintf(out, out_sz, "%s", g_es.history[best_idx] + len);
            if (out_rep && rep_sz > 0) snprintf(out_rep, rep_sz, "%s", g_es.history[best_idx]);
            if (out_rep_start) *out_rep_start = 0;
            return 1;
        }
    }
    {
        int best_idx = -1;
        long best_ts = -1;
        for (int i = g_es.history_count - 1; i >= 0; i--) {
            if (cwd[0] && g_es.hist_cwd[i] && es_cwd_eq(g_es.hist_cwd[i], cwd)) {
                continue;
            }
            if (es_smart_prefix(g_es.history[i], buf, len) && strlen(g_es.history[i]) > len &&
                es_history_entry_valid_here(g_es.history[i])) {
                if (best_idx < 0 || g_es.hist_ts[i] > best_ts) {
                    best_idx = i;
                    best_ts = g_es.hist_ts[i];
                }
            }
        }
        if (best_idx >= 0) {
            snprintf(out, out_sz, "%s", g_es.history[best_idx] + len);
            if (out_rep && rep_sz > 0) snprintf(out_rep, rep_sz, "%s", g_es.history[best_idx]);
            if (out_rep_start) *out_rep_start = 0;
            return 1;
        }
    }
    if (find_bin_suggestion_ex(buf, len, out, out_sz, out_rep, rep_sz)) {
        if (out_rep_start) *out_rep_start = 0;
        return 1;
    }
    return find_arg_suggestion_ex(buf, len, out, out_sz, out_rep, rep_sz, out_rep_start);
}

static int find_suggestion(const char *buf, size_t len, char *out, size_t out_sz) {
    return find_suggestion_ex(buf, len, out, out_sz, NULL, 0, NULL);
}

static int is_operator_char(char c) {
    return c == '|' || c == '&' || c == ';' || c == '>' || c == '<';
}

static int is_number_word(const char *word) {
    if (!word || !*word) {
        return 0;
    }
    const char *p = word;
    if (*p == '-') {
        p++;
    }
    if (!*p) {
        return 0;
    }
    int has_digit = 0;
    int has_dot = 0;
    while (*p) {
        if (isdigit((unsigned char)*p)) {
            has_digit = 1;
        } else if (*p == '.' && !has_dot) {
            has_dot = 1;
        } else {
            return 0;
        }
        p++;
    }
    return has_digit;
}

static int is_path_cmd(const char *cmd) {
    if (!cmd || !*cmd) {
        return 0;
    }
    static const char *const cmds[] = {
        "cd", "z", "ls", "cat", "rm", "cp", "mv", "mkdir", "rmdir",
        "touch", "head", "tail", "less", "more", "vim", "nvim", "nano",
        "source", ".", "chmod", "chown", "stat", "file", "du", "open",
        NULL
    };
    for (int i = 0; cmds[i]; i++) {
        if (strcmp(cmd, cmds[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

static int is_keyword_word(const char *word) {
    return strcmp(word, "if") == 0 || strcmp(word, "then") == 0 ||
           strcmp(word, "elif") == 0 || strcmp(word, "else") == 0 ||
           strcmp(word, "end") == 0 || strcmp(word, "fi") == 0 ||
           strcmp(word, "for") == 0 || strcmp(word, "in") == 0 ||
           strcmp(word, "while") == 0 || strcmp(word, "until") == 0 || strcmp(word, "loop") == 0 ||
           strcmp(word, "do") == 0 || strcmp(word, "done") == 0 ||
           strcmp(word, "case") == 0 || strcmp(word, "esac") == 0 ||
           strcmp(word, "fn") == 0 || strcmp(word, "function") == 0;
}

static int has_cmd_prefix_match(const char *prefix) {
    if (!prefix || !*prefix) {
        return 0;
    }
    size_t plen = strlen(prefix);
    static const char *const kwords[] = {
        "if", "then", "elif", "else", "end", "fi", "for", "in", "while", "until", "loop", "do", "done", "case", "esac", "fn", "function",
        "cd", "z", "ls", "pwd", "exit", "echo", "set", "export", "unset", "env",
        "alias", "unalias", "source", "history", "clear", "type", "which", "read",
        "has", "exists", "is_interactive", "test", "true", "false", "jobs", "fg", "bg", "disown", "set_color", "functions", "abbr", "commandline", "count", "return", "bind", "open", "get", "rg", "fd", "tre", "help",
        NULL
    };
    for (int i = 0; kwords[i]; i++) {
        if (strncmp(kwords[i], prefix, plen) == 0 && kwords[i][plen] != '\0') {
            return 1;
        }
    }
    for (int i = 0; i < g_es.alias_count; i++) {
        if (strncmp(g_es.aliases[i].name, prefix, plen) == 0 && g_es.aliases[i].name[plen] != '\0') {
            return 1;
        }
    }
    for (int i = 0; i < g_es.func_count; i++) {
        if (strncmp(g_es.funcs[i].name, prefix, plen) == 0 && g_es.funcs[i].name[plen] != '\0') {
            return 1;
        }
    }
    char sug[ES_MAX_SUGGEST];
    return find_bin_suggestion(prefix, plen, sug, sizeof(sug));
}

static int classify_path_word(const char *word, int dirs_only) {
    if (!word || !*word || word[0] == '-') {
        return 0;
    }
    if (g_es.interactive && g_probe_req_fd >= 0) {
        int cls = 0;
        if (es_probe_query('C', dirs_only, word, &cls, NULL, 0, NULL, 0)) {
            return cls;
        }
        return -1;
    }
    char expanded[ES_MAX_PATH];
    const char *path = word;
    if (word[0] == '~' && (word[1] == '\0' || word[1] == '/')) {
        const char *home = getenv("HOME");
        if (home) {
            snprintf(expanded, sizeof(expanded), "%s%s", home, word + 1);
            path = expanded;
        }
    }
    struct stat st;
    if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) {
            return 1;
        }
        return dirs_only ? 0 : 2;
    }
    char dir[ES_MAX_PATH];
    const char *slash = strrchr(path, '/');
    const char *base = path;
    if (slash) {
        size_t dlen = (size_t)(slash - path);
        if (dlen == 0) {
            strcpy(dir, "/");
        } else if (dlen < sizeof(dir)) {
            memcpy(dir, path, dlen);
            dir[dlen] = '\0';
        } else {
            return 0;
        }
        base = slash + 1;
    } else {
        strcpy(dir, ".");
    }
    size_t blen = strlen(base);
    if (blen == 0) {
        return 0;
    }
    DIR *dp = opendir(dir);
    if (!dp) {
        return 0;
    }
    struct dirent *de;
    int found = 0;
    while ((de = readdir(dp)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) {
            continue;
        }
        if (base[0] != '.' && de->d_name[0] == '.') {
            continue;
        }
        if (es_utf8_ci_prefix(de->d_name, base, blen)) {
            if (dirs_only) {
                char full[ES_MAX_PATH];
                if (strcmp(dir, "/") == 0) {
                    snprintf(full, sizeof(full), "/%s", de->d_name);
                } else if (strcmp(dir, ".") == 0) {
                    snprintf(full, sizeof(full), "%s", de->d_name);
                } else {
                    snprintf(full, sizeof(full), "%s/%s", dir, de->d_name);
                }
                if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) {
                    found = 1;
                    break;
                }
            } else {
                found = 1;
                break;
            }
        }
    }
    closedir(dp);
    return found ? 3 : 0;
}

static void render_highlighted(const char *buf, size_t len, char *out, size_t out_sz) {
    size_t op = 0;
    if (!g_es.highlight_enabled) {
        size_t copy = len < out_sz - 1 ? len : out_sz - 1;
        memcpy(out, buf, copy);
        out[copy] = '\0';
        return;
    }
    size_t i = 0;
    int expect_cmd = 1;
    char cur_cmd[ES_MAX_PATH] = "";
    out[0] = '\0';
    while (i < len && op + 32 < out_sz) {
        if (buf[i] == ' ' || buf[i] == '\t') {
            out[op++] = buf[i++];
            out[op] = '\0';
            continue;
        }
        if (buf[i] == '#') {
            const char *col = ES_COL_COMMENT;
            size_t cl = strlen(col);
            memcpy(out + op, col, cl);
            op += cl;
            while (i < len && op + 16 < out_sz) {
                out[op++] = buf[i++];
            }
            cl = strlen(ES_COL_RESET);
            memcpy(out + op, ES_COL_RESET, cl);
            op += cl;
            out[op] = '\0';
            break;
        }
        if (buf[i] == '\'' || buf[i] == '"') {
            char q = buf[i];
            const char *col = ES_COL_STRING;
            size_t cl = strlen(col);
            memcpy(out + op, col, cl);
            op += cl;
            out[op++] = buf[i++];
            while (i < len && op + 16 < out_sz) {
                out[op++] = buf[i];
                if (buf[i] == '\\' && q == '"' && i + 1 < len) {
                    i++;
                    out[op++] = buf[i++];
                    continue;
                }
                if (buf[i++] == q) {
                    break;
                }
            }
            cl = strlen(ES_COL_RESET);
            memcpy(out + op, ES_COL_RESET, cl);
            op += cl;
            out[op] = '\0';
            expect_cmd = 0;
            continue;
        }
        if (is_operator_char(buf[i])) {
            const char *col = ES_COL_OP;
            size_t cl = strlen(col);
            memcpy(out + op, col, cl);
            op += cl;
            while (i < len && is_operator_char(buf[i]) && op + 16 < out_sz) {
                out[op++] = buf[i++];
            }
            cl = strlen(ES_COL_RESET);
            memcpy(out + op, ES_COL_RESET, cl);
            op += cl;
            out[op] = '\0';
            expect_cmd = 1;
            cur_cmd[0] = '\0';
            continue;
        }
        if (buf[i] == '$' && i + 1 < len && buf[i + 1] == '\'') {
            const char *col = ES_COL_STRING;
            size_t cl = strlen(col);
            memcpy(out + op, col, cl);
            op += cl;
            out[op++] = buf[i++];
            out[op++] = buf[i++];
            while (i < len && op + 16 < out_sz) {
                if (buf[i] == '\\' && i + 1 < len) {
                    out[op++] = buf[i++];
                    out[op++] = buf[i++];
                    continue;
                }
                out[op++] = buf[i];
                if (buf[i++] == '\'') break;
            }
            cl = strlen(ES_COL_RESET);
            memcpy(out + op, ES_COL_RESET, cl);
            op += cl;
            out[op] = '\0';
            expect_cmd = 0;
            continue;
        }
        if (buf[i] == '$') {
            const char *col = ES_COL_VAR;
            size_t cl = strlen(col);
            memcpy(out + op, col, cl);
            op += cl;
            out[op++] = buf[i++];
            while (i < len && (isalnum((unsigned char)buf[i]) || buf[i] == '_' || buf[i] == '?' || buf[i] == '$' || buf[i] == '{' || buf[i] == '}') && op + 16 < out_sz) {
                out[op++] = buf[i++];
            }
            cl = strlen(ES_COL_RESET);
            memcpy(out + op, ES_COL_RESET, cl);
            op += cl;
            out[op] = '\0';
            expect_cmd = 0;
            continue;
        }

        size_t start = i;
        while (i < len && buf[i] != ' ' && buf[i] != '\t' && buf[i] != '\'' && buf[i] != '"') {
            if (is_operator_char(buf[i])) {
                if (buf[i] == '&' && (i + 1 >= len || buf[i + 1] != '&')) {
                    int in_url = 0;
                    for (size_t u = start; u + 2 < i; u++) {
                        if (buf[u] == ':' && buf[u + 1] == '/' && buf[u + 2] == '/') {
                            in_url = 1;
                            break;
                        }
                    }
                    if (in_url) {
                        i++;
                        continue;
                    }
                }
                break;
            }
            i++;
        }
        size_t wlen = i - start;
        char word[ES_MAX_PATH];
        if (wlen >= sizeof(word)) {
            wlen = sizeof(word) - 1;
        }
        memcpy(word, buf + start, wlen);
        word[wlen] = '\0';

        const char *col = NULL;
        const char *end_col = ES_COL_RESET;
        if (expect_cmd) {
            snprintf(cur_cmd, sizeof(cur_cmd), "%s", word);
            if (es_is_builtin(word) || is_keyword_word(word)) {
                col = ES_COL_BUILTIN;
            } else if (es_get_alias(word) || es_get_func(word)) {
                col = ES_COL_ALIAS;
            } else if (strchr(word, '/')) {
                int xok = 0;
                int pcls = classify_path_word(word, 0);
                if (pcls == 1) {
                    col = ES_COL_PATH_DIR;
                } else if (es_probe_query('X', 0, word, &xok, NULL, 0, NULL, 0) && xok) {
                    col = ES_COL_CMD_OK;
                } else if (pcls == 3) {
                    col = ES_COL_CMD_PARTIAL;
                } else if (pcls < 0) {
                    col = NULL;
                } else {
                    col = ES_COL_CMD_BAD;
                }
            } else if (es_is_in_path(word)) {
                col = ES_COL_CMD_OK;
            } else if (strchr(word, '=')) {
                col = ES_COL_VAR;
            } else if (has_cmd_prefix_match(word)) {
                col = ES_COL_CMD_PARTIAL;
            } else {
                col = ES_COL_CMD_BAD;
            }
            expect_cmd = 0;
        } else if (word[0] == '-' && word[1] != '\0' && !is_number_word(word)) {
            col = ES_COL_FLAG;
        } else if (is_number_word(word)) {
            col = ES_COL_NUM;
        } else if (strstr(word, "://") != NULL) {
            col = NULL;
        } else {
            int dirs_only = (strcmp(cur_cmd, "cd") == 0 || strcmp(cur_cmd, "z") == 0);
            int pcls = classify_path_word(word, dirs_only);
            if (pcls == 1) {
                col = ES_COL_PATH_DIR;
            } else if (pcls == 2) {
                col = ES_COL_PATH_FILE;
            } else if (pcls == 3) {
                col = ES_COL_PATH_PARTIAL;
            } else if (pcls < 0) {
                col = NULL;
            } else if (strchr(word, '/') || (word[0] == '~' && (word[1] == '\0' || word[1] == '/')) || is_path_cmd(cur_cmd)) {
                col = ES_COL_PATH_BAD;
            }
        }

        if (col && op + strlen(col) + wlen + strlen(end_col) + 2 < out_sz) {
            memcpy(out + op, col, strlen(col));
            op += strlen(col);
            memcpy(out + op, buf + start, i - start);
            op += i - start;
            memcpy(out + op, end_col, strlen(end_col));
            op += strlen(end_col);
            out[op] = '\0';
        } else if (op + (i - start) + 1 < out_sz) {
            memcpy(out + op, buf + start, i - start);
            op += i - start;
            out[op] = '\0';
        }
    }
}

static int g_prev_cursor_row = 0;
static int g_prev_end_row = 0;
static int g_prev_cols = 0;
static volatile sig_atomic_t g_winch = 0;

static void handle_sigwinch(int sig) {
    (void)sig;
    g_winch = 1;
}

static pid_t es_waitpid_retry(pid_t pid, int *status, int options) {
    pid_t r;
    do {
        r = waitpid(pid, status, options);
    } while (r < 0 && errno == EINTR);
    return r;
}

static void refresh_line(const char *prompt, const char *rprompt, const char *buf, size_t len, size_t pos, int show_suggest) {
    size_t hl_need = len * 2 + 256;
    size_t out_need = len * 3 + 1024;
    if (hl_need < 1024) hl_need = 1024;
    if (out_need < 2048) out_need = 2048;
    char *hl = es_ensure_buf(&g_es.render_hl, &g_es.render_hl_cap, hl_need);
    char *out = es_ensure_buf(&g_es.render_out, &g_es.render_out_cap, out_need);
    if (!hl || !out) return;
    size_t hl_cap = g_es.render_hl_cap;
    size_t out_cap = g_es.render_out_cap;
    char suggest[ES_MAX_SUGGEST];
    render_highlighted(buf, len, hl, hl_cap);

    int plen = visible_len(prompt);
    int vis_len = es_utf8_vis_prefix(buf, len);
    int vis_pos = es_utf8_vis_prefix(buf, pos <= len ? pos : len);
    int cols = term_cols();
    if (cols < 1) cols = 1;
    int has_sug = (show_suggest && pos == len) ? find_suggestion(buf, len, suggest, sizeof(suggest)) : 0;
    int suglen = 0;
    size_t sug_bytes = 0;
    if (has_sug) {
        sug_bytes = strlen(suggest);
        suglen = es_utf8_vis_prefix(suggest, sug_bytes);
        if (suglen == 0) {
            has_sug = 0;
            sug_bytes = 0;
            suggest[0] = '\0';
        } else {
            size_t need_more = strlen(prompt) + strlen(hl) + sug_bytes + (rprompt ? strlen(rprompt) : 0) + 512;
            if (need_more > out_cap) {
                out = es_ensure_buf(&g_es.render_out, &g_es.render_out_cap, need_more);
                if (!out) return;
                out_cap = g_es.render_out_cap;
            }
        }
    }
    int rlen = (rprompt && rprompt[0]) ? visible_len(rprompt) : 0;

    int total_vis = plen + vis_len + suglen;
    int draw_end_row = total_vis > 0 ? (total_vis - 1) / cols : 0;
    int cursor_abs = plen + vis_pos;
    int cursor_row = cursor_abs / cols;
    int cursor_col = (cursor_abs % cols) + 1;

    if (g_prev_cols > 0 && g_prev_cols != cols) {
        g_prev_cursor_row = 0;
        g_prev_end_row = 0;
    }
    size_t n = 0;
    n += (size_t)snprintf(out + n, out_cap - n, "\x1b[?2026h");
    if (g_prev_cursor_row > 0) {
        n += (size_t)snprintf(out + n, out_cap - n, "\x1b[%dA", g_prev_cursor_row);
    }
    n += (size_t)snprintf(out + n, out_cap - n, "\r\x1b[J%s%s", prompt, hl);
    if (has_sug && n + strlen(suggest) + 32 < out_cap) {
        n += (size_t)snprintf(out + n, out_cap - n, "%s%s%s", ES_COL_SUGGEST, suggest, ES_COL_RESET);
    }
    if (rlen > 0 && draw_end_row == 0 && total_vis + rlen + 2 < cols) {
        int rcol = cols - rlen + 1;
        n += (size_t)snprintf(out + n, out_cap - n, "\x1b[%dG%s", rcol, rprompt);
    }
    if (draw_end_row > cursor_row) {
        n += (size_t)snprintf(out + n, out_cap - n, "\x1b[%dA", draw_end_row - cursor_row);
    } else if (cursor_row > draw_end_row) {
        for (int i = draw_end_row; i < cursor_row && n + 8 < out_cap; i++) {
            n += (size_t)snprintf(out + n, out_cap - n, "\r\n");
        }
    }
    n += (size_t)snprintf(out + n, out_cap - n, "\r\x1b[%dG\x1b[?2026l", cursor_col);

    g_prev_cursor_row = cursor_row;
    g_prev_end_row = cursor_row > draw_end_row ? cursor_row : draw_end_row;
    g_prev_cols = cols;

    es_write_all(STDOUT_FILENO, out, n);
}

static size_t es_utf8_char_len(unsigned char c) {
    if ((c & 0x80) == 0) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1;
}

static int run_history_menu(const char *prompt, const char *rprompt, char *buf, size_t buf_sz) {
    char query[ES_MAX_SUGGEST];
    strncpy(query, buf, sizeof(query) - 1);
    query[sizeof(query) - 1] = '\0';
    size_t qlen = strlen(query);
    int sel = 0;
    int first_frame = 1;

    while (1) {
        const char *matches[ES_MAX_HISTORY];
        int ranks[ES_MAX_HISTORY];
        int mcount = 0;
        for (int i = g_es.history_count - 1; i >= 0 && mcount < ES_MAX_HISTORY; i--) {
            int rank = 0;
            if (qlen > 0) {
                rank = es_match_rank(g_es.history[i], query, qlen);
                if (rank <= 0) {
                    continue;
                }
            }
            int dup = 0;
            for (int j = 0; j < mcount; j++) {
                if (strcmp(matches[j], g_es.history[i]) == 0) {
                    dup = 1;
                    break;
                }
            }
            if (dup) continue;
            if (qlen == 0) {
                ranks[mcount] = 0;
                matches[mcount++] = g_es.history[i];
                continue;
            }
            int tier = rank / 10000;
            int ins = mcount;
            while (ins > 0 && (ranks[ins - 1] / 10000) > tier) {
                ins--;
            }
            for (int j = mcount; j > ins; j--) {
                matches[j] = matches[j - 1];
                ranks[j] = ranks[j - 1];
            }
            matches[ins] = g_es.history[i];
            ranks[ins] = rank;
            mcount++;
        }
        if (mcount == 0) {
            sel = 0;
        } else if (sel >= mcount) {
            sel = mcount - 1;
        } else if (sel < 0) {
            sel = 0;
        }

        int cols = term_cols();
        if (cols < 20) cols = 20;

        int max_w = 0;
        int measure = mcount < (ES_MAX_MENU_ROWS * 8) ? mcount : (ES_MAX_MENU_ROWS * 8);
        for (int i = 0; i < measure; i++) {
            int l = visible_len(matches[i]);
            if (l > max_w) max_w = l;
        }
        int max_cell = cols > 5 ? cols - 4 : 18;
        if (max_cell > 44 && mcount > ES_MAX_MENU_ROWS) {
            max_cell = 44;
        }
        if (max_w > max_cell) max_w = max_cell;
        if (max_w < 8) max_w = 8;

        int col_w = max_w + 3;
        int ncols = (cols > 1 ? cols - 1 : cols) / col_w;
        if (ncols < 1) ncols = 1;
        int total_rows = (mcount + ncols - 1) / ncols;
        int vis_rows = total_rows < ES_MAX_MENU_ROWS ? total_rows : ES_MAX_MENU_ROWS;
        int sel_row = mcount > 0 ? (sel / ncols) : 0;
        int row_offset = sel_row >= vis_rows ? sel_row - vis_rows + 1 : 0;
        if (row_offset < 0) row_offset = 0;

        const char *preview = mcount > 0 ? matches[sel] : buf;
        size_t preview_len = strlen(preview);
        int plen = visible_len(prompt);
        int avail_prev = cols - plen - 1;
        if (avail_prev < 1) avail_prev = 1;
        int prev_vis = 0;
        size_t fit_len = es_utf8_fit_cols(preview, preview_len, avail_prev, &prev_vis);
        int prev_trunc = (fit_len < preview_len);
        if (prev_trunc && avail_prev > 1) {
            fit_len = es_utf8_fit_cols(preview, preview_len, avail_prev - 1, &prev_vis);
        }
        size_t hl_need = fit_len * 2 + 256;
        if (hl_need < 2048) hl_need = 2048;
        char *hl = es_ensure_buf(&g_es.render_hl, &g_es.render_hl_cap, hl_need);
        if (!hl) return 0;
        render_highlighted(preview, fit_len, hl, g_es.render_hl_cap);

        size_t frame_need = (size_t)(vis_rows + 3) * (size_t)(cols * 4 + 128) + fit_len * 2 + 1024;
        if (frame_need < 4096) frame_need = 4096;
        char *frame = es_ensure_buf(&g_es.render_out, &g_es.render_out_cap, frame_need);
        if (!frame) return 0;
        size_t frame_sz = g_es.render_out_cap;

        int rlen = (rprompt && rprompt[0]) ? visible_len(rprompt) : 0;
        size_t n = 0;
        n += (size_t)snprintf(frame + n, frame_sz - n, "\x1b[?2026h%s\r%s%s%s\x1b[K",
                              first_frame ? "" : "\x1b[1A", prompt, hl, prev_trunc ? "…" : "");
        first_frame = 0;
        int shown_prev_vis = prev_vis + (prev_trunc ? 1 : 0);
        if (rlen > 0 && plen + shown_prev_vis + rlen + 2 < cols) {
            int rcol = cols - rlen + 1;
            n += (size_t)snprintf(frame + n, frame_sz - n, "\x1b[%dG%s", rcol, rprompt);
        }

        const char *hdr = "history> ";
        int hdr_len = (int)strlen(hdr);
        int qvis = visible_len(query);
        char status[32];
        if (mcount > 0) {
            snprintf(status, sizeof(status), "%d/%d", sel + 1, mcount);
        } else {
            snprintf(status, sizeof(status), "no matches");
        }
        int status_len = (int)strlen(status);
        n += (size_t)snprintf(frame + n, frame_sz - n, "\r\n\x1b[J%s%s%s%s%s",
                              ES_COL_CYAN, ES_COL_BOLD, hdr, ES_COL_RESET, query);
        if (hdr_len + qvis + status_len + 2 < cols) {
            int scol = cols - status_len + 1;
            n += (size_t)snprintf(frame + n, frame_sz - n, "\x1b[%dG%s%s%s",
                                  scol, mcount > 0 ? ES_COL_SUGGEST : ES_COL_RED, status, ES_COL_RESET);
        }

        int text_w = col_w > 3 ? col_w - 3 : col_w;
        for (int r = 0; r < vis_rows && n + 256 < frame_sz; r++) {
            n += (size_t)snprintf(frame + n, frame_sz - n, "\r\n");
            for (int c = 0; c < ncols && n + 256 < frame_sz; c++) {
                int idx = (row_offset + r) * ncols + c;
                if (idx >= mcount) break;
                const char *entry = matches[idx];
                int selected = (idx == sel);
                size_t elen = strlen(entry);
                int vis = 0;
                size_t show_len = es_utf8_fit_cols(entry, elen, text_w, &vis);
                int trunc = (show_len < elen);
                if (trunc && text_w > 1) {
                    show_len = es_utf8_fit_cols(entry, elen, text_w - 1, &vis);
                }
                int pad = col_w - 2 - vis - (trunc ? 1 : 0);
                if (pad < 0) pad = 0;
                if (selected) {
                    n += (size_t)snprintf(frame + n, frame_sz - n, "%s ", ES_COL_TAB_SEL);
                } else {
                    n += (size_t)snprintf(frame + n, frame_sz - n, "%s ", ES_COL_TAB_ITEM);
                }
                size_t i = 0;
                while (i < show_len && n + 64 < frame_sz) {
                    if (qlen > 0 && i + qlen <= elen && es_smart_prefix(entry + i, query, qlen)) {
                        size_t mlen = qlen;
                        if (i + mlen > show_len) mlen = show_len - i;
                        if (selected) {
                            n += (size_t)snprintf(frame + n, frame_sz - n, "%s%s%.*s%s%s",
                                                  ES_COL_YELLOW, ES_COL_UNDERLINE, (int)mlen, entry + i,
                                                  ES_COL_NO_UNDERLINE, ES_COL_TAB_SEL);
                        } else {
                            n += (size_t)snprintf(frame + n, frame_sz - n, "%s%s%.*s%s%s",
                                                  ES_COL_CYAN, ES_COL_BOLD, (int)mlen, entry + i,
                                                  ES_COL_RESET, ES_COL_TAB_ITEM);
                        }
                        i += mlen;
                    } else {
                        size_t cl = es_utf8_char_len((unsigned char)entry[i]);
                        if (i + cl > show_len) cl = show_len - i;
                        memcpy(frame + n, entry + i, cl);
                        n += cl;
                        frame[n] = '\0';
                        i += cl;
                    }
                }
                if (trunc && n + 16 < frame_sz) {
                    n += (size_t)snprintf(frame + n, frame_sz - n, "…");
                }
                n += (size_t)snprintf(frame + n, frame_sz - n, " %s%*s",
                                      ES_COL_RESET, pad, "");
            }
        }

        if (vis_rows > 0) {
            n += (size_t)snprintf(frame + n, frame_sz - n, "\x1b[%dA", vis_rows);
        }
        int cur = hdr_len + qvis + 1;
        n += (size_t)snprintf(frame + n, frame_sz - n, "\r\x1b[%dG\x1b[?2026l", cur);

        ssize_t w = write(STDOUT_FILENO, frame, n);
        (void)w;

        int key = read_key();
        if (key == ES_KEY_ENTER_CR || key == ES_KEY_ENTER_LF) {
            const char *clr = "\r\x1b[J\x1b[1A";
            w = write(STDOUT_FILENO, clr, strlen(clr));
            (void)w;
            if (mcount > 0) {
                snprintf(buf, buf_sz, "%s", matches[sel]);
                return 1;
            }
            return 0;
        }
        if (key == ES_KEY_ESC || key == ES_KEY_CTRL_C || key == ES_KEY_CTRL_D) {
            const char *clr = "\r\x1b[J\x1b[1A";
            w = write(STDOUT_FILENO, clr, strlen(clr));
            (void)w;
            return 0;
        }
        if (key == ES_KEY_ARROW_DOWN || key == ES_KEY_CTRL_N) {
            if (mcount > 0) {
                if (sel + ncols < mcount) {
                    sel += ncols;
                } else {
                    sel %= ncols;
                }
            }
        } else if (key == ES_KEY_ARROW_UP || key == ES_KEY_CTRL_P) {
            if (mcount > 0) {
                if (sel - ncols >= 0) {
                    sel -= ncols;
                } else {
                    int col = sel % ncols;
                    int last = ((total_rows - 1) * ncols) + col;
                    if (last >= mcount) last -= ncols;
                    sel = last >= 0 ? last : 0;
                }
            }
        } else if (key == ES_KEY_ARROW_RIGHT || key == ES_KEY_CTRL_R || key == ES_KEY_TAB) {
            if (mcount > 0) sel = (sel + 1) % mcount;
        } else if (key == ES_KEY_ARROW_LEFT || key == ES_KEY_SHIFT_TAB) {
            if (mcount > 0) sel = (sel - 1 + mcount) % mcount;
        } else if (key == ES_KEY_BACKSPACE || key == ES_KEY_CTRL_H) {
            if (qlen > 0) {
                qlen--;
                while (qlen > 0 && ((unsigned char)query[qlen] & 0xC0) == 0x80) qlen--;
                query[qlen] = '\0';
                sel = 0;
            }
        } else if (key == ES_KEY_CTRL_W) {
            while (qlen > 0 && (query[qlen - 1] == ' ' || query[qlen - 1] == '\t')) qlen--;
            while (qlen > 0 && query[qlen - 1] != ' ' && query[qlen - 1] != '\t') qlen--;
            query[qlen] = '\0';
            sel = 0;
        } else if (key == ES_KEY_CTRL_U) {
            query[0] = '\0';
            qlen = 0;
            sel = 0;
        } else if (key >= 32 && key < 256 && qlen + 1 < sizeof(query)) {
            size_t need = es_utf8_char_len((unsigned char)key);
            char u[5];
            u[0] = (char)key;
            size_t got = 1;
            while (got < need && got < 4) {
                unsigned char nb = 0;
                if (read_byte_raw(&nb) <= 0) break;
                u[got++] = (char)nb;
            }
            if (qlen + got < sizeof(query)) {
                memcpy(query + qlen, u, got);
                qlen += got;
                query[qlen] = '\0';
                sel = 0;
            }
        }
    }
}

static int try_paste_cmd(const char *cmd, char *out, size_t out_sz) {
    FILE *fp = popen(cmd, "r");
    if (!fp) {
        return 0;
    }
    size_t total = 0;
    int ch;
    while ((ch = fgetc(fp)) != EOF && total + 1 < out_sz) {
        if (ch == '\r') {
            continue;
        }
        if (ch == '\n') {
            ch = ' ';
        }
        out[total++] = (char)ch;
    }
    out[total] = '\0';
    return (pclose(fp) == 0 && total > 0);
}

static int get_clipboard(char *out, size_t out_sz) {
    const char *cmds[] = { ES_CLIP_WL, ES_CLIP_XCLIP, ES_CLIP_XSEL, ES_CLIP_PB, NULL };
    for (int i = 0; cmds[i]; i++) {
        if (try_paste_cmd(cmds[i], out, out_sz)) {
            return 1;
        }
    }
    return 0;
}

static void insert_str(char *buf, size_t buf_sz, size_t *len, size_t *pos, const char *s) {
    if (!buf || !len || !pos || !s || buf_sz == 0 || *len + 1 >= buf_sz) {
        return;
    }
    if (*pos > *len) {
        *pos = *len;
    }
    size_t slen = strlen(s);
    size_t avail = buf_sz - *len - 1;
    if (slen > avail) {
        slen = avail;
    }
    if (slen == 0) {
        return;
    }
    memmove(buf + *pos + slen, buf + *pos, *len - *pos + 1);
    memcpy(buf + *pos, s, slen);
    *len += slen;
    *pos += slen;
}

static int cmp_str_ptr(const void *a, const void *b) {
    const char *const *x = (const char *const *)a;
    const char *const *y = (const char *const *)b;
    return strcasecmp(*x, *y);
}

static void add_unique_match(char **matches, int *mcount, const char *item) {
    if (*mcount >= ES_MAX_MATCHES) {
        return;
    }
    for (int i = 0; i < *mcount; i++) {
        if (strcmp(matches[i], item) == 0) {
            return;
        }
    }
    matches[(*mcount)++] = strdup(item);
}

static void replace_word_in_buf(char *buf, size_t buf_sz, size_t *len, size_t *pos, size_t start, const char *rep) {
    memmove(buf + start, buf + *pos, *len - *pos + 1);
    *len -= (*pos - start);
    *pos = start;
    insert_str(buf, buf_sz, len, pos, rep);
}

static size_t es_utf8_fit_cols(const char *s, size_t slen, int max_cols, int *out_cols) {
    size_t i = 0;
    int cols = 0;
    while (i < slen) {
        size_t clen = 1;
        unsigned int cp = es_utf8_cp_at(s + i, slen - i, &clen);
        if (clen == 0) break;
        int cw = es_cp_width(cp);
        if (cw < 0) cw = 0;
        if (cols + cw > max_cols) {
            break;
        }
        cols += cw;
        i += clen;
    }
    if (out_cols) *out_cols = cols;
    return i;
}

static void draw_tab_pager(const char *prompt, const char *rprompt, const char *buf, size_t len, size_t pos,
                           char **matches, int mcount, int sel) {
    refresh_line(prompt, rprompt, buf, len, pos, 0);
    int plen = visible_len(prompt);
    int cols_term = term_cols();
    if (cols_term < 10) cols_term = 10;
    int max_w = 0;
    for (int i = 0; i < mcount; i++) {
        int mw = es_utf8_vis_prefix(matches[i], strlen(matches[i]));
        if (mw > max_w) {
            max_w = mw;
        }
    }
    int col_w = max_w + 2;
    if (col_w < 8) {
        col_w = 8;
    }
    if (col_w > cols_term - 1) {
        col_w = cols_term - 1;
    }
    int ncols = (cols_term - 1) / col_w;
    if (ncols < 1) {
        ncols = 1;
    }
    int total_rows = (mcount + ncols - 1) / ncols;
    int vis_rows = total_rows < ES_MAX_TAB_ROWS ? total_rows : ES_MAX_TAB_ROWS;
    if (vis_rows <= 0) return;
    int sel_row = sel / ncols;
    int start_row = 0;
    if (sel_row >= vis_rows) {
        start_row = sel_row - vis_rows + 1;
    }

    size_t frame_cap = (size_t)vis_rows * (size_t)(cols_term * 4 + 64) + 512;
    if (frame_cap < 4096) frame_cap = 4096;
    char *frame = es_ensure_buf(&g_es.render_out, &g_es.render_out_cap, frame_cap);
    if (!frame) return;
    frame_cap = g_es.render_out_cap;
    size_t n = 0;
    n += (size_t)snprintf(frame + n, frame_cap - n, "\x1b[?2026h");
    int down_to_end = g_prev_end_row - g_prev_cursor_row;
    if (down_to_end > 0) {
        n += (size_t)snprintf(frame + n, frame_cap - n, "\x1b[%dB", down_to_end);
    }
    n += (size_t)snprintf(frame + n, frame_cap - n, "\r\n\x1b[J");
    for (int r = 0; r < vis_rows && n + 256 < frame_cap; r++) {
        int row = start_row + r;
        int row_used = 0;
        if (r > 0) {
            n += (size_t)snprintf(frame + n, frame_cap - n, "\r\n");
        }
        for (int c = 0; c < ncols && n + 256 < frame_cap; c++) {
            int idx = row * ncols + c;
            if (idx >= mcount) {
                break;
            }
            const char *m = matches[idx];
            size_t mlen = strlen(m);
            int max_draw = cols_term - 1 - row_used;
            if (max_draw <= 0) {
                break;
            }
            int cell_max = col_w < max_draw ? col_w : max_draw;
            int draw_cols = 0;
            size_t draw_bytes = es_utf8_fit_cols(m, mlen, cell_max, &draw_cols);
            int pad = col_w - draw_cols;
            if (pad < 0) pad = 0;
            if (draw_cols + pad > max_draw) pad = max_draw - draw_cols;
            if (idx == sel) {
                n += (size_t)snprintf(frame + n, frame_cap - n, "%s%.*s%s%*s",
                                      ES_COL_TAB_SEL, (int)draw_bytes, m, ES_COL_RESET, pad, "");
            } else {
                n += (size_t)snprintf(frame + n, frame_cap - n, "%s%.*s%s%*s",
                                      ES_COL_TAB_ITEM, (int)draw_bytes, m, ES_COL_RESET, pad, "");
            }
            row_used += draw_cols + pad;
        }
    }
    int up_rows = vis_rows + down_to_end;
    int cur_vis = es_utf8_vis_prefix(buf, pos);
    int cur_col = ((plen + cur_vis) % cols_term) + 1;
    if (up_rows > 0) {
        n += (size_t)snprintf(frame + n, frame_cap - n, "\x1b[%dA", up_rows);
    }
    n += (size_t)snprintf(frame + n, frame_cap - n, "\r\x1b[%dG\x1b[?2026l", cur_col);
    ssize_t w = write(STDOUT_FILENO, frame, n);
    (void)w;
}

static void clear_tab_pager(void) {
    int step = (g_prev_end_row - g_prev_cursor_row) + 1;
    if (step < 1) step = 1;
    char seq[64];
    int sn = snprintf(seq, sizeof(seq), "\x1b[?2026h\x1b[%dB\r\x1b[J\x1b[%dA\x1b[?2026l", step, step);
    if (sn > 0) {
        ssize_t w = write(STDOUT_FILENO, seq, (size_t)sn);
        (void)w;
    }
}

static int handle_tab(const char *prompt, const char *rprompt, char *buf, size_t buf_sz, size_t *len, size_t *pos, int reverse) {
    size_t start = *pos;
    while (start > 0 && buf[start - 1] != ' ' && buf[start - 1] != '\t' && !is_operator_char(buf[start - 1])) {
        start--;
    }
    size_t wlen = *pos - start;
    char prefix[ES_MAX_PATH];
    if (wlen >= sizeof(prefix)) {
        return 0;
    }
    memcpy(prefix, buf + start, wlen);
    prefix[wlen] = '\0';

    int is_cmd = 1;
    size_t cmd_start = 0;
    while (cmd_start < start && (buf[cmd_start] == ' ' || buf[cmd_start] == '\t')) {
        cmd_start++;
    }
    for (size_t i = cmd_start; i < start; i++) {
        if (buf[i] != ' ' && buf[i] != '\t') {
            is_cmd = 0;
            break;
        }
    }
    int only_dirs = 0;
    int arg_mode = ES_ARG_FILES;
    char first_cmd[ES_MAX_NAME];
    first_cmd[0] = '\0';
    if (!is_cmd) {
        size_t fi = 0;
        while (cmd_start + fi < start && buf[cmd_start + fi] != ' ' && buf[cmd_start + fi] != '\t' && fi + 1 < sizeof(first_cmd)) {
            first_cmd[fi] = buf[cmd_start + fi];
            fi++;
        }
        first_cmd[fi] = '\0';
        int arg_idx = es_count_arg_index(buf, cmd_start + fi, start);
        arg_mode = es_cmd_arg_mode(first_cmd, arg_idx);
        if (arg_mode == ES_ARG_DIRS) {
            only_dirs = 1;
        }
    }

    char *matches[ES_MAX_MATCHES];
    int mcount = 0;

    if (is_cmd && !strchr(prefix, '/')) {
        for (int i = 0; k_builtins[i] && mcount < ES_MAX_MATCHES; i++) {
            if (es_smart_prefix(k_builtins[i], prefix, wlen)) {
                add_unique_match(matches, &mcount, k_builtins[i]);
            }
        }
        for (int i = 0; i < g_es.alias_count && mcount < ES_MAX_MATCHES; i++) {
            if (es_smart_prefix(g_es.aliases[i].name, prefix, wlen)) {
                add_unique_match(matches, &mcount, g_es.aliases[i].name);
            }
        }
        for (int i = 0; i < g_es.func_count && mcount < ES_MAX_MATCHES; i++) {
            if (es_smart_prefix(g_es.funcs[i].name, prefix, wlen)) {
                add_unique_match(matches, &mcount, g_es.funcs[i].name);
            }
        }
        if (wlen > 0) {
            const char *path = getenv("PATH");
            if (path) {
                char dir[ES_MAX_PATH];
                const char *p = path;
                while (*p && mcount < ES_MAX_MATCHES) {
                    const char *colon = strchr(p, ':');
                    size_t dlen = colon ? (size_t)(colon - p) : strlen(p);
                    if (dlen > 0 && dlen < sizeof(dir)) {
                        memcpy(dir, p, dlen);
                        dir[dlen] = '\0';
                        DIR *d = opendir(dir);
                        if (d) {
                            struct dirent *de;
                            while ((de = readdir(d)) && mcount < ES_MAX_MATCHES) {
                                if (de->d_name[0] != '.' && es_smart_prefix(de->d_name, prefix, wlen)) {
                                    size_t nlen = strlen(de->d_name);
                                    char full[ES_MAX_PATH];
                                    struct stat st;
                                    if (dlen + nlen + 2 <= sizeof(full)) {
                                        memcpy(full, dir, dlen);
                                        full[dlen] = '/';
                                        memcpy(full + dlen + 1, de->d_name, nlen + 1);
                                        if (stat(full, &st) == 0 && !S_ISDIR(st.st_mode) && access(full, X_OK) == 0) {
                                            add_unique_match(matches, &mcount, de->d_name);
                                        }
                                    }
                                }
                            }
                            closedir(d);
                        }
                    }
                    if (!colon) break;
                    p = colon + 1;
                }
            }
        }
    } else if (arg_mode == ES_ARG_NONE) {
        return 0;
    } else if (arg_mode == ES_ARG_SUBCMD && !strchr(prefix, '/')) {
        const char *const *subs = es_cmd_subcmds(first_cmd);
        if (subs) {
            for (int i = 0; subs[i] && mcount < ES_MAX_MATCHES; i++) {
                if (wlen == 0 || es_match_rank(subs[i], prefix, wlen) > 0) {
                    add_unique_match(matches, &mcount, subs[i]);
                }
            }
        }
    } else {
        char dpath[ES_MAX_PATH] = ".";
        char disp_dir[ES_MAX_PATH] = "";
        const char *base = prefix;
        const char *slash = strrchr(prefix, '/');
        if (slash) {
            size_t dlen = (size_t)(slash - prefix);
            if (dlen == 0) {
                strcpy(dpath, "/");
                strcpy(disp_dir, "/");
            } else {
                memcpy(disp_dir, prefix, dlen);
                disp_dir[dlen] = '\0';
                if (disp_dir[0] == '~' && (disp_dir[1] == '\0' || disp_dir[1] == '/')) {
                    const char *home = getenv("HOME");
                    if (home) {
                        snprintf(dpath, sizeof(dpath), "%s%s", home, disp_dir + 1);
                    } else {
                        snprintf(dpath, sizeof(dpath), "%s", disp_dir);
                    }
                } else {
                    snprintf(dpath, sizeof(dpath), "%s", disp_dir);
                }
            }
            base = slash + 1;
        }
        size_t blen = strlen(base);
        DIR *d = opendir(dpath);
        if (d) {
            struct dirent *de;
            while ((de = readdir(d)) && mcount < ES_MAX_MATCHES) {
                if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) {
                    continue;
                }
                if (blen == 0 && de->d_name[0] == '.') {
                    continue;
                }
                if (es_utf8_ci_prefix(de->d_name, base, blen)) {
                    char full[ES_MAX_PATH];
                    char esc[ES_MAX_PATH / 2];
                    struct stat st;
                    int is_dir = 0;
                    snprintf(full, sizeof(full), "%s/%s", dpath, de->d_name);
                    if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) {
                        is_dir = 1;
                    }
                    if (only_dirs && !is_dir) {
                        continue;
                    }
                    es_escape_path_word(de->d_name, esc, sizeof(esc));
                    char entry[ES_MAX_PATH];
                    if (slash) {
                        if (strcmp(disp_dir, "/") == 0) {
                            snprintf(entry, sizeof(entry), "/%s%s", esc, is_dir ? "/" : "");
                        } else {
                            snprintf(entry, sizeof(entry), "%s/%s%s", disp_dir, esc, is_dir ? "/" : "");
                        }
                    } else {
                        snprintf(entry, sizeof(entry), "%s%s", esc, is_dir ? "/" : "");
                    }
                    add_unique_match(matches, &mcount, entry);
                }
            }
            closedir(d);
        }
        if (!is_cmd && blen > 0 && mcount == 0) {
            for (int i = g_es.history_count - 1; i >= 0 && mcount < ES_MAX_MATCHES; i--) {
                const char *h = g_es.history[i];
                if (es_smart_prefix(h, buf, *pos) && strlen(h) > *pos && es_history_entry_valid_here(h)) {
                    const char *hw = h + start;
                    char cand[ES_MAX_PATH];
                    size_t ci = 0;
                    while (hw[ci] && hw[ci] != ' ' && hw[ci] != '\t' && !is_operator_char(hw[ci]) && ci + 1 < sizeof(cand)) {
                        cand[ci] = hw[ci];
                        ci++;
                    }
                    cand[ci] = '\0';
                    if (ci > wlen) {
                        add_unique_match(matches, &mcount, cand);
                    }
                }
            }
        }
        if (blen > 0 && mcount == 0) {
            DIR *d2 = opendir(dpath);
            if (d2) {
                struct dirent *de;
                while ((de = readdir(d2)) && mcount < ES_MAX_MATCHES) {
                    if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) {
                        continue;
                    }
                    if (es_match_rank(de->d_name, base, blen) > 0) {
                        char full[ES_MAX_PATH];
                        char esc[ES_MAX_PATH / 2];
                        struct stat st;
                        int is_dir = 0;
                        snprintf(full, sizeof(full), "%s/%s", dpath, de->d_name);
                        if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) {
                            is_dir = 1;
                        }
                        if (only_dirs && !is_dir) {
                            continue;
                        }
                        es_escape_path_word(de->d_name, esc, sizeof(esc));
                        char entry[ES_MAX_PATH];
                        if (slash) {
                            if (strcmp(disp_dir, "/") == 0) {
                                snprintf(entry, sizeof(entry), "/%s%s", esc, is_dir ? "/" : "");
                            } else {
                                snprintf(entry, sizeof(entry), "%s/%s%s", disp_dir, esc, is_dir ? "/" : "");
                            }
                        } else {
                            snprintf(entry, sizeof(entry), "%s%s", esc, is_dir ? "/" : "");
                        }
                        add_unique_match(matches, &mcount, entry);
                    }
                }
                closedir(d2);
            }
        }
        if (only_dirs && !slash && blen > 0 && mcount < ES_MAX_MATCHES) {
            char cwd[ES_MAX_PATH] = "";
            if (!getcwd(cwd, sizeof(cwd))) {
                cwd[0] = '\0';
            }
            for (int i = 0; i < g_es.dir_count && mcount < ES_MAX_MATCHES; i++) {
                es_dir_entry *e = &g_es.dirs[i];
                if (strcmp(e->path, cwd) == 0) {
                    continue;
                }
                const char *dbase = es_path_basename(e->path);
                if (!*dbase || !es_smart_prefix(dbase, base, blen)) {
                    continue;
                }
                struct stat st;
                if (stat(e->path, &st) != 0 || !S_ISDIR(st.st_mode)) {
                    continue;
                }
                char entry[ES_MAX_PATH];
                snprintf(entry, sizeof(entry), "%s/", dbase);
                add_unique_match(matches, &mcount, entry);
            }
        }
    }

    if (mcount == 0) {
        return 0;
    }
    if (mcount == 1) {
        replace_word_in_buf(buf, buf_sz, len, pos, start, matches[0]);
        free(matches[0]);
        return 0;
    }

    qsort(matches, (size_t)mcount, sizeof(char *), cmp_str_ptr);

    size_t common = strlen(matches[0]);
    for (int i = 1; i < mcount; i++) {
        size_t j = 0;
        while (j < common && matches[0][j] == matches[i][j]) {
            j++;
        }
        common = j;
    }
    if (common > wlen) {
        char part[ES_MAX_PATH];
        memcpy(part, matches[0], common);
        part[common] = '\0';
        replace_word_in_buf(buf, buf_sz, len, pos, start, part);
    }

    char orig_buf[ES_MAX_LINE];
    snprintf(orig_buf, sizeof(orig_buf), "%s", buf);
    size_t orig_len = *len;
    size_t orig_pos = *pos;

    int sel = reverse ? (mcount - 1) : 0;
    int pending_key = 0;
    int cols_term = term_cols();
    int max_len = 0;
    for (int i = 0; i < mcount; i++) {
        int ml = es_utf8_vis_prefix(matches[i], strlen(matches[i]));
        if (ml > max_len) {
            max_len = ml;
        }
    }
    int col_w = max_len + 2;
    if (col_w < 8) col_w = 8;
    if (col_w > cols_term - 1) col_w = cols_term - 1;
    int ncols = (cols_term - 1) / col_w;
    if (ncols < 1) ncols = 1;

    replace_word_in_buf(buf, buf_sz, len, pos, start, matches[sel]);
    draw_tab_pager(prompt, rprompt, buf, *len, *pos, matches, mcount, sel);

    while (1) {
        int key = read_key();
        if (key == ES_KEY_TAB || key == ES_KEY_ARROW_RIGHT || key == ES_KEY_CTRL_F) {
            sel = (sel + 1) % mcount;
        } else if (key == ES_KEY_SHIFT_TAB || key == ES_KEY_ARROW_LEFT || key == ES_KEY_CTRL_B) {
            sel = (sel - 1 + mcount) % mcount;
        } else if (key == ES_KEY_ARROW_DOWN || key == ES_KEY_CTRL_N) {
            if (sel + ncols < mcount) {
                sel += ncols;
            } else {
                sel = sel % ncols;
            }
        } else if (key == ES_KEY_ARROW_UP || key == ES_KEY_CTRL_P) {
            if (sel - ncols >= 0) {
                sel -= ncols;
            } else {
                int col = sel % ncols;
                int last = col;
                while (last + ncols < mcount) {
                    last += ncols;
                }
                sel = last;
            }
        } else if (key == ES_KEY_ENTER_CR || key == ES_KEY_ENTER_LF) {
            clear_tab_pager();
            break;
        } else if (key == ES_KEY_ESC || key == ES_KEY_CTRL_C) {
            snprintf(buf, buf_sz, "%s", orig_buf);
            *len = orig_len;
            *pos = orig_pos;
            clear_tab_pager();
            break;
        } else {
            clear_tab_pager();
            pending_key = key;
            break;
        }
        replace_word_in_buf(buf, buf_sz, len, pos, start, matches[sel]);
        draw_tab_pager(prompt, rprompt, buf, *len, *pos, matches, mcount, sel);
    }

    for (int i = 0; i < mcount; i++) {
        free(matches[i]);
    }
    return pending_key;
}

static int es_read_line(const char *prompt, const char *rprompt, char *buf, size_t buf_sz) {
    if (enable_raw() == -1) {
        printf("%s", prompt);
        fflush(stdout);
        if (!fgets(buf, (int)buf_sz, stdin)) {
            return -1;
        }
        size_t l = strlen(buf);
        while (l > 0 && (buf[l - 1] == '\n' || buf[l - 1] == '\r')) {
            buf[--l] = '\0';
        }
        return (int)l;
    }

    size_t len = 0;
    size_t pos = 0;
    int hist_idx = g_es.history_count;
    int in_paste = 0;
    char saved_line[ES_MAX_LINE] = "";
    buf[0] = '\0';

    char cur_prompt[ES_MAX_PATH];
    char cur_rprompt[ES_MAX_PATH];
    snprintf(cur_prompt, sizeof(cur_prompt), "%s", prompt ? prompt : "");
    snprintf(cur_rprompt, sizeof(cur_rprompt), "%s", rprompt ? rprompt : "");

    g_prev_cursor_row = 0;
    g_prev_end_row = 0;
    g_prev_cols = term_cols();
    g_winch = 0;
    refresh_line(cur_prompt, cur_rprompt, buf, len, pos, 1);

    while (1) {
        if (g_winch || term_cols() != g_prev_cols) {
            g_winch = 0;
            refresh_line(cur_prompt, cur_rprompt, buf, len, pos, 1);
        }
        if (g_unget_byte < 0) {
            struct pollfd pfds[2];
            nfds_t nfds = 1;
            pfds[0].fd = STDIN_FILENO;
            pfds[0].events = POLLIN;
            if (g_probe_res_fd >= 0) {
                pfds[1].fd = g_probe_res_fd;
                pfds[1].events = POLLIN;
                nfds = 2;
            }
            int pr = poll(pfds, nfds, ES_CONFIG_POLL_MS);
            if (pr < 0) {
                if (errno == EINTR) {
                    if (g_winch || term_cols() != g_prev_cols) {
                        g_winch = 0;
                        refresh_line(cur_prompt, cur_rprompt, buf, len, pos, 1);
                    }
                    continue;
                }
                disable_raw();
                return -1;
            }
            if (pr == 0) {
                if (g_winch || term_cols() != g_prev_cols) {
                    g_winch = 0;
                    refresh_line(cur_prompt, cur_rprompt, buf, len, pos, 1);
                } else if (!in_paste && es_maybe_reload_config()) {
                    es_build_prompt(cur_prompt, sizeof(cur_prompt));
                    es_build_rprompt(cur_rprompt, sizeof(cur_rprompt));
                    refresh_line(cur_prompt, cur_rprompt, buf, len, pos, 1);
                }
                continue;
            }
            if (nfds == 2) {
                if (pfds[1].revents & (POLLHUP | POLLERR | POLLNVAL)) {
                    es_probe_stop();
                } else if ((pfds[1].revents & POLLIN) && es_probe_drain()) {
                    refresh_line(cur_prompt, cur_rprompt, buf, len, pos, 1);
                }
            }
            if (!(pfds[0].revents & (POLLIN | POLLHUP | POLLERR))) {
                continue;
            }
        }
        int key = read_key();
        if (key < 0) {
            disable_raw();
            return -1;
        }
        if (key == ES_KEY_PASTE_START) {
            in_paste = 1;
            continue;
        }
        if (key == ES_KEY_PASTE_END) {
            in_paste = 0;
            refresh_line(cur_prompt, cur_rprompt, buf, len, pos, 1);
            continue;
        }
        if (in_paste) {
            if (key == ES_KEY_ENTER_CR || key == ES_KEY_ENTER_LF) {
                continue;
            }
            if (key >= 32 && key < 256 && len + 1 < buf_sz) {
                char s[2] = { (char)key, '\0' };
                insert_str(buf, buf_sz, &len, &pos, s);
            }
            continue;
        }

        {
            const char *bound = es_find_bind(key);
            if (bound) {
                if (bound[0] != '\0') {
                    char *bound_cmd = strdup(bound);
                    if (g_prev_cursor_row > 0) {
                        char mv[32];
                        int mn = snprintf(mv, sizeof(mv), "\x1b[%dA", g_prev_cursor_row);
                        if (mn > 0) {
                            ssize_t mw = write(STDOUT_FILENO, mv, (size_t)mn);
                            (void)mw;
                        }
                    }
                    ssize_t w = write(STDOUT_FILENO, "\r", 1);
                    (void)w;
                    disable_raw();
                    int saved_status = g_es.last_status;
                    if (bound_cmd) {
                        es_exec_line(bound_cmd);
                        free(bound_cmd);
                    } else {
                        es_exec_line(bound);
                    }
                    g_es.last_status = saved_status;
                    g_prev_cursor_row = 0;
                    g_prev_end_row = 0;
                    enable_raw();
                    es_build_prompt(cur_prompt, sizeof(cur_prompt));
                    es_build_rprompt(cur_rprompt, sizeof(cur_rprompt));
                }
                refresh_line(cur_prompt, cur_rprompt, buf, len, pos, 1);
                continue;
            }
        }

        switch (key) {
            case ES_KEY_ENTER_CR:
            case ES_KEY_ENTER_LF: {
                refresh_line(cur_prompt, cur_rprompt, buf, len, pos, 0);
                if (g_prev_end_row > g_prev_cursor_row) {
                    char mv[32];
                    int mn = snprintf(mv, sizeof(mv), "\x1b[%dB", g_prev_end_row - g_prev_cursor_row);
                    if (mn > 0) {
                        ssize_t mw = write(STDOUT_FILENO, mv, (size_t)mn);
                        (void)mw;
                    }
                }
                g_prev_cursor_row = 0;
                g_prev_end_row = 0;
                ssize_t w = write(STDOUT_FILENO, "\r\n", 2);
                (void)w;
                disable_raw();
                buf[len] = '\0';
                return (int)len;
            }
            case ES_KEY_CTRL_A:
            case ES_KEY_HOME:
                pos = 0;
                break;
            case ES_KEY_CTRL_E:
            case ES_KEY_END:
                pos = len;
                break;
            case ES_KEY_CTRL_B:
            case ES_KEY_ARROW_LEFT:
                pos = es_utf8_prev(buf, pos);
                break;
            case ES_KEY_CTRL_LEFT:
                while (pos > 0 && (buf[pos - 1] == ' ' || buf[pos - 1] == '\t' || buf[pos - 1] == '/')) {
                    pos--;
                }
                while (pos > 0 && buf[pos - 1] != ' ' && buf[pos - 1] != '\t' && buf[pos - 1] != '/') {
                    pos--;
                }
                break;
            case ES_KEY_CTRL_RIGHT:
                if (pos < len) {
                    while (pos < len && buf[pos] != ' ' && buf[pos] != '\t' && buf[pos] != '/') {
                        pos = es_utf8_next(buf, len, pos);
                    }
                    while (pos < len && (buf[pos] == ' ' || buf[pos] == '\t' || buf[pos] == '/')) {
                        pos = es_utf8_next(buf, len, pos);
                    }
                } else {
                    char sug[ES_MAX_SUGGEST];
                    char rep[ES_MAX_LINE];
                    size_t rep_start = len;
                    if (find_suggestion_ex(buf, len, sug, sizeof(sug), rep, sizeof(rep), &rep_start) && sug[0] != '\0') {
                        if (rep[0] != '\0' && rep_start <= len) {
                            size_t rlen = strlen(rep);
                            size_t pref = len - rep_start;
                            size_t take = pref <= rlen ? pref : rlen;
                            while (take < rlen && rep[take] != ' ' && rep[take] != '\t' && rep[take] != '/') {
                                take = es_utf8_next(rep, rlen, take);
                            }
                            while (take < rlen && (rep[take] == ' ' || rep[take] == '\t' || rep[take] == '/')) {
                                take = es_utf8_next(rep, rlen, take);
                            }
                            if (take <= pref) take = rlen;
                            if (take < sizeof(rep)) {
                                rep[take] = '\0';
                            }
                            buf[rep_start] = '\0';
                            len = rep_start;
                            pos = rep_start;
                            insert_str(buf, buf_sz, &len, &pos, rep);
                        } else {
                            size_t slen = strlen(sug);
                            size_t take = 0;
                            while (take < slen && sug[take] != ' ' && sug[take] != '\t' && sug[take] != '/') {
                                take = es_utf8_next(sug, slen, take);
                            }
                            while (take < slen && (sug[take] == ' ' || sug[take] == '\t' || sug[take] == '/')) {
                                take = es_utf8_next(sug, slen, take);
                            }
                            if (take == 0) take = slen;
                            if (take < sizeof(sug)) {
                                sug[take] = '\0';
                            }
                            insert_str(buf, buf_sz, &len, &pos, sug);
                        }
                    }
                }
                break;
            case ES_KEY_CTRL_F:
            case ES_KEY_ARROW_RIGHT:
                if (pos < len) {
                    pos = es_utf8_next(buf, len, pos);
                } else {
                    char sug[ES_MAX_SUGGEST];
                    char rep[ES_MAX_LINE];
                    size_t rep_start = len;
                    if (find_suggestion_ex(buf, len, sug, sizeof(sug), rep, sizeof(rep), &rep_start) && sug[0] != '\0') {
                        if (rep[0] != '\0' && rep_start <= len) {
                            buf[rep_start] = '\0';
                            len = rep_start;
                            pos = rep_start;
                            insert_str(buf, buf_sz, &len, &pos, rep);
                        } else {
                            insert_str(buf, buf_sz, &len, &pos, sug);
                        }
                    }
                }
                break;
            case ES_KEY_CTRL_R:
                if (g_prev_cursor_row > 0) {
                    char mv[32];
                    int mn = snprintf(mv, sizeof(mv), "\x1b[%dA", g_prev_cursor_row);
                    if (mn > 0) {
                        ssize_t mw = write(STDOUT_FILENO, mv, (size_t)mn);
                        (void)mw;
                    }
                }
                if (run_history_menu(cur_prompt, cur_rprompt, buf, buf_sz)) {
                    len = strlen(buf);
                    pos = len;
                }
                g_prev_cursor_row = 0;
                g_prev_end_row = 0;
                break;
            case ES_KEY_CTRL_V: {
                char clip[ES_MAX_LINE];
                if (get_clipboard(clip, sizeof(clip))) {
                    insert_str(buf, buf_sz, &len, &pos, clip);
                } else {
                    unsigned char lit = 0;
                    if (read_byte_raw(&lit) == 1 && lit != 0) {
                        char s[2] = { (char)lit, '\0' };
                        insert_str(buf, buf_sz, &len, &pos, s);
                    }
                }
                break;
            }
            case ES_KEY_CTRL_C:
                g_es.last_status = 130;
                buf[0] = '\0';
                len = 0;
                pos = 0;
                hist_idx = g_es.history_count;
                saved_line[0] = '\0';
                break;
            case ES_KEY_CTRL_D:
                if (len == 0) {
                    ssize_t w = write(STDOUT_FILENO, "\r\n", 2);
                    (void)w;
                    disable_raw();
                    return -1;
                }
                if (pos < len) {
                    size_t nxt = es_utf8_next(buf, len, pos);
                    size_t dlen = nxt - pos;
                    memmove(buf + pos, buf + nxt, len - nxt + 1);
                    len -= dlen;
                }
                break;
            case ES_KEY_BACKSPACE:
                if (pos > 0) {
                    size_t prev = es_utf8_prev(buf, pos);
                    size_t dlen = pos - prev;
                    memmove(buf + prev, buf + pos, len - pos + 1);
                    pos = prev;
                    len -= dlen;
                }
                break;
            case ES_KEY_CTRL_BACKSPACE:
            case ES_KEY_CTRL_H: {
                size_t old = pos;
                while (pos > 0 && (buf[pos - 1] == ' ' || buf[pos - 1] == '\t')) {
                    pos--;
                }
                while (pos > 0 && buf[pos - 1] != ' ' && buf[pos - 1] != '\t') {
                    pos--;
                }
                memmove(buf + pos, buf + old, len - old + 1);
                len -= (old - pos);
                break;
            }
            case ES_KEY_DELETE:
                if (pos < len) {
                    size_t nxt = es_utf8_next(buf, len, pos);
                    size_t dlen = nxt - pos;
                    memmove(buf + pos, buf + nxt, len - nxt + 1);
                    len -= dlen;
                }
                break;
            case ES_KEY_CTRL_U:
                if (pos > 0) {
                    memmove(buf, buf + pos, len - pos + 1);
                    len -= pos;
                    pos = 0;
                }
                break;
            case ES_KEY_CTRL_K:
                buf[pos] = '\0';
                len = pos;
                break;
            case ES_KEY_CTRL_W: {
                size_t old = pos;
                while (pos > 0 && !is_word_ch((unsigned char)buf[pos - 1])) {
                    pos--;
                }
                while (pos > 0 && is_word_ch((unsigned char)buf[pos - 1])) {
                    pos--;
                }
                memmove(buf + pos, buf + old, len - old + 1);
                len -= (old - pos);
                break;
            }
            case ES_KEY_CTRL_L: {
                g_prev_cursor_row = 0;
                g_prev_end_row = 0;
                ssize_t w = write(STDOUT_FILENO, "\x1b[2J\x1b[H", 7);
                (void)w;
                break;
            }
            case ES_KEY_ARROW_UP:
            case ES_KEY_CTRL_P:
                if (hist_idx > 0) {
                    if (hist_idx == g_es.history_count) {
                        snprintf(saved_line, sizeof(saved_line), "%s", buf);
                    }
                    hist_idx--;
                    strncpy(buf, g_es.history[hist_idx], buf_sz - 1);
                    buf[buf_sz - 1] = '\0';
                    len = strlen(buf);
                    pos = len;
                }
                break;
            case ES_KEY_ARROW_DOWN:
            case ES_KEY_CTRL_N:
                if (hist_idx < g_es.history_count) {
                    hist_idx++;
                    snprintf(buf, buf_sz, "%s", hist_idx == g_es.history_count ? saved_line : g_es.history[hist_idx]);
                    buf[buf_sz - 1] = '\0';
                    len = strlen(buf);
                    pos = len;
                }
                break;
            case ES_KEY_TAB:
            case ES_KEY_SHIFT_TAB: {
                int pk = handle_tab(prompt, rprompt, buf, buf_sz, &len, &pos, key == ES_KEY_SHIFT_TAB);
                if (pk >= 32 && pk < 256) {
                    char s[2] = { (char)pk, '\0' };
                    insert_str(buf, buf_sz, &len, &pos, s);
                } else if (pk == ES_KEY_BACKSPACE || pk == ES_KEY_CTRL_H) {
                    if (pos > 0) {
                        memmove(buf + pos - 1, buf + pos, len - pos + 1);
                        pos--;
                        len--;
                    }
                }
                break;
            }
            default:
                if (key >= 32 && key < 256) {
                    size_t need = es_utf8_char_len((unsigned char)key);
                    char s[5];
                    s[0] = (char)key;
                    size_t got = 1;
                    while (got < need && got < 4) {
                        unsigned char nb = 0;
                        if (read_byte_raw(&nb) <= 0) break;
                        s[got++] = (char)nb;
                    }
                    s[got] = '\0';
                    insert_str(buf, buf_sz, &len, &pos, s);
                }
                break;
        }
        refresh_line(cur_prompt, cur_rprompt, buf, len, pos, 1);
    }
}

static void buf_append_ch(char **buf, size_t *cap, size_t *len, char c) {
    if (*len + 2 >= *cap) {
        size_t ncap = *cap ? *cap * 2 : 64;
        char *p = realloc(*buf, ncap);
        if (!p) {
            return;
        }
        *buf = p;
        *cap = ncap;
    }
    (*buf)[(*len)++] = c;
    (*buf)[*len] = '\0';
}

static void buf_append_str(char **buf, size_t *cap, size_t *len, const char *s) {
    if (!s || !*s) {
        return;
    }
    size_t slen = strlen(s);
    if (*len + slen + 1 > *cap) {
        size_t ncap = *cap ? *cap : 64;
        while (ncap < *len + slen + 1) {
            ncap *= 2;
        }
        char *p = realloc(*buf, ncap);
        if (!p) {
            return;
        }
        *buf = p;
        *cap = ncap;
    }
    memcpy(*buf + *len, s, slen);
    *len += slen;
    (*buf)[*len] = '\0';
}

static char *run_cmd_subst(const char *cmd) {
    int pfd[2];
    if (pipe(pfd) != 0) {
        return strdup("");
    }
    pid_t pid = fork();
    if (pid == 0) {
        close(pfd[0]);
        dup2(pfd[1], STDOUT_FILENO);
        close(pfd[1]);
        g_es.interactive = 0;
        g_es.reloading_config = 0;
        int rc = es_exec_line(cmd);
        fflush(stdout);
        _exit(rc);
    }
    close(pfd[1]);
    size_t cap = ES_READ_BUF;
    size_t len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    char tmp[1024];
    ssize_t n;
    while ((n = read(pfd[0], tmp, sizeof(tmp))) > 0) {
        for (ssize_t i = 0; i < n; i++) {
            buf_append_ch(&out, &cap, &len, tmp[i]);
        }
    }
    close(pfd[0]);
    int status = 0;
    es_waitpid_retry(pid, &status, 0);
    while (len > 0 && (out[len - 1] == '\n' || out[len - 1] == '\r')) {
        out[--len] = '\0';
    }
    return out;
}

static char *es_expand_word(const char *word) {
    size_t cap = strlen(word) + 64;
    size_t len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    int in_sq = 0;
    int in_dq = 0;
    size_t i = 0;

    if (word[0] == '~' && (word[1] == '\0' || word[1] == '/')) {
        const char *home = getenv("HOME");
        if (home) {
            buf_append_str(&out, &cap, &len, home);
            i = 1;
        }
    }

    while (word[i]) {
        char c = word[i];
        if (c == '\'' && !in_dq) {
            in_sq = !in_sq;
            i++;
            continue;
        }
        if (c == '"' && !in_sq) {
            in_dq = !in_dq;
            i++;
            continue;
        }
        if (c == '\\' && !in_sq && word[i + 1]) {
            if (in_dq) {
                char nxt = word[i + 1];
                if (nxt == '"' || nxt == '\\' || nxt == '$' || nxt == '`') {
                    buf_append_ch(&out, &cap, &len, nxt);
                    i += 2;
                    continue;
                }
            } else {
                buf_append_ch(&out, &cap, &len, word[i + 1]);
                i += 2;
                continue;
            }
        }
        if (c == '(' && !in_sq && !in_dq) {
            int depth = 1;
            size_t start = i + 1;
            size_t j = start;
            while (word[j] && depth > 0) {
                if (word[j] == '(') depth++;
                else if (word[j] == ')') depth--;
                if (depth > 0) j++;
            }
            char *sub = strndup(word + start, j - start);
            char *res = run_cmd_subst(sub);
            buf_append_str(&out, &cap, &len, res);
            free(sub);
            free(res);
            i = word[j] ? j + 1 : j;
            continue;
        }
        if (c == '`' && !in_sq) {
            size_t start = i + 1;
            size_t j = start;
            size_t scap = 64, slen = 0;
            char *sub = malloc(scap);
            if (sub) {
                sub[0] = '\0';
                while (word[j] && word[j] != '`') {
                    if (word[j] == '\\' && (word[j + 1] == '`' || word[j + 1] == '\\' || word[j + 1] == '$')) {
                        buf_append_ch(&sub, &scap, &slen, word[j + 1]);
                        j += 2;
                        continue;
                    }
                    buf_append_ch(&sub, &scap, &slen, word[j++]);
                }
                char *res = run_cmd_subst(sub);
                buf_append_str(&out, &cap, &len, res);
                free(res);
                free(sub);
            } else {
                while (word[j] && word[j] != '`') j++;
            }
            i = word[j] ? j + 1 : j;
            continue;
        }
        if (c == '$' && !in_sq && !in_dq && word[i + 1] == '\'') {
            i += 2;
            while (word[i] && word[i] != '\'') {
                if (word[i] == '\\' && word[i + 1]) {
                    char e = word[i + 1];
                    i += 2;
                    if (e == 'n') buf_append_ch(&out, &cap, &len, '\n');
                    else if (e == 'r') buf_append_ch(&out, &cap, &len, '\r');
                    else if (e == 't') buf_append_ch(&out, &cap, &len, '\t');
                    else if (e == 'a') buf_append_ch(&out, &cap, &len, '\a');
                    else if (e == 'b') buf_append_ch(&out, &cap, &len, '\b');
                    else if (e == 'f') buf_append_ch(&out, &cap, &len, '\f');
                    else if (e == 'v') buf_append_ch(&out, &cap, &len, '\v');
                    else if (e == 'e' || e == 'E') buf_append_ch(&out, &cap, &len, 0x1b);
                    else if (e == '\\' || e == '\'' || e == '"' || e == '?') buf_append_ch(&out, &cap, &len, e);
                    else if (e == 'x' && isxdigit((unsigned char)word[i])) {
                        int v = 0;
                        for (int k = 0; k < 2 && isxdigit((unsigned char)word[i]); k++, i++) {
                            char h = word[i];
                            v = v * 16 + (isdigit((unsigned char)h) ? h - '0' : (tolower((unsigned char)h) - 'a' + 10));
                        }
                        buf_append_ch(&out, &cap, &len, (char)v);
                    } else if (e >= '0' && e <= '7') {
                        int v = e - '0';
                        for (int k = 0; k < 2 && word[i] >= '0' && word[i] <= '7'; k++, i++) {
                            v = v * 8 + (word[i] - '0');
                        }
                        buf_append_ch(&out, &cap, &len, (char)v);
                    } else {
                        buf_append_ch(&out, &cap, &len, '\\');
                        buf_append_ch(&out, &cap, &len, e);
                    }
                    continue;
                }
                buf_append_ch(&out, &cap, &len, word[i++]);
            }
            if (word[i] == '\'') i++;
            continue;
        }
        if (c == '$' && !in_sq) {
            if (word[i + 1] == '(' && word[i + 2] == '(') {
                int depth = 2;
                size_t start = i + 3;
                size_t j = start;
                while (word[j] && depth > 0) {
                    if (word[j] == '(') depth++;
                    else if (word[j] == ')') depth--;
                    if (depth > 0) j++;
                }
                size_t elen = j - start;
                if (elen > 0 && word[j] == ')' && j > start && word[j - 1] == ')') {
                    elen--;
                }
                char *expr = strndup(word + start, elen);
                if (expr) {
                    char *exp_expr = strchr(expr, '$') ? es_expand_word(expr) : NULL;
                    long long val = es_arith_eval(exp_expr ? exp_expr : expr);
                    char num[64];
                    snprintf(num, sizeof(num), "%lld", val);
                    buf_append_str(&out, &cap, &len, num);
                    free(exp_expr);
                    free(expr);
                }
                i = word[j] ? j + 1 : j;
                continue;
            }
            if (word[i + 1] == '(') {
                int depth = 1;
                size_t start = i + 2;
                size_t j = start;
                while (word[j] && depth > 0) {
                    if (word[j] == '(') depth++;
                    else if (word[j] == ')') depth--;
                    if (depth > 0) j++;
                }
                char *sub = strndup(word + start, j - start);
                char *res = run_cmd_subst(sub);
                buf_append_str(&out, &cap, &len, res);
                free(sub);
                free(res);
                i = word[j] ? j + 1 : j;
                continue;
            }
            if (word[i + 1] == '?') {
                char num[32];
                snprintf(num, sizeof(num), "%d", g_es.last_status);
                buf_append_str(&out, &cap, &len, num);
                i += 2;
                continue;
            }
            if (word[i + 1] == '$') {
                char num[32];
                snprintf(num, sizeof(num), "%d", (int)getpid());
                buf_append_str(&out, &cap, &len, num);
                i += 2;
                continue;
            }
            if (word[i + 1] == '#') {
                char *val = es_get_var("#");
                buf_append_str(&out, &cap, &len, val ? val : "0");
                i += 2;
                continue;
            }
            if (word[i + 1] == '@' || word[i + 1] == '*') {
                char k[2] = { word[i + 1], '\0' };
                char *val = es_get_var(k);
                if (!val) val = es_get_var("argv");
                if (val) buf_append_str(&out, &cap, &len, val);
                i += 2;
                continue;
            }
            if (word[i + 1] == '{') {
                size_t start = i + 2;
                size_t j = start;
                int bdepth = 1;
                while (word[j] && bdepth > 0) {
                    if (word[j] == '{') bdepth++;
                    else if (word[j] == '}') bdepth--;
                    if (bdepth > 0) j++;
                }
                size_t vlen = j - start;
                char *inner = strndup(word + start, vlen);
                if (inner) {
                    if (inner[0] == '#' && inner[1] != '\0') {
                        char *val = es_get_var(inner + 1);
                        char num[32];
                        snprintf(num, sizeof(num), "%zu", val ? strlen(val) : 0);
                        buf_append_str(&out, &cap, &len, num);
                    } else {
                        char *op_p = inner;
                        while (*op_p && (isalnum((unsigned char)*op_p) || *op_p == '_')) op_p++;
                        if (*op_p == '\0') {
                            if (strcmp(inner, "status") == 0) {
                                char num[32];
                                snprintf(num, sizeof(num), "%d", g_es.last_status);
                                buf_append_str(&out, &cap, &len, num);
                            } else {
                                char *val = es_get_var(inner);
                                if (val) buf_append_str(&out, &cap, &len, val);
                            }
                        } else if (op_p > inner) {
                            char *vname = strndup(inner, (size_t)(op_p - inner));
                            char *val = es_get_var(vname);
                            int has_colon = (*op_p == ':');
                            const char *rest = has_colon ? op_p + 1 : op_p;
                            char op1 = rest[0];
                            char op2 = rest[1];
                            if (op1 == '-' || op1 == '=' || op1 == '+') {
                                char *arg = es_expand_word(rest + 1);
                                int is_empty_or_unset = has_colon ? (!val || !val[0]) : (val == NULL);
                                if (op1 == '-') {
                                    buf_append_str(&out, &cap, &len, is_empty_or_unset ? arg : val);
                                } else if (op1 == '=') {
                                    if (is_empty_or_unset) {
                                        es_set_var(vname, arg, 0);
                                        buf_append_str(&out, &cap, &len, arg);
                                    } else {
                                        buf_append_str(&out, &cap, &len, val);
                                    }
                                } else {
                                    if (!is_empty_or_unset) {
                                        buf_append_str(&out, &cap, &len, arg);
                                    }
                                }
                                free(arg);
                            } else if (!has_colon && (op1 == '#' || op1 == '%')) {
                                int is_double = (op2 == op1);
                                char *pat = es_expand_word(rest + (is_double ? 2 : 1));
                                if (val) {
                                    size_t vl = strlen(val);
                                    if (op1 == '#') {
                                        size_t cut = 0;
                                        if (is_double) {
                                            for (size_t k = vl; ; k--) {
                                                char *pre = strndup(val, k);
                                                int m = (fnmatch(pat, pre, 0) == 0);
                                                free(pre);
                                                if (m) { cut = k; break; }
                                                if (k == 0) break;
                                            }
                                        } else {
                                            for (size_t k = 0; k <= vl; k++) {
                                                char *pre = strndup(val, k);
                                                int m = (fnmatch(pat, pre, 0) == 0);
                                                free(pre);
                                                if (m) { cut = k; break; }
                                            }
                                        }
                                        buf_append_str(&out, &cap, &len, val + cut);
                                    } else {
                                        size_t keep = vl;
                                        if (is_double) {
                                            for (size_t k = 0; k <= vl; k++) {
                                                if (fnmatch(pat, val + k, 0) == 0) { keep = k; break; }
                                            }
                                        } else {
                                            for (size_t k = vl; ; k--) {
                                                if (fnmatch(pat, val + k, 0) == 0) { keep = k; break; }
                                                if (k == 0) break;
                                            }
                                        }
                                        char *res = strndup(val, keep);
                                        buf_append_str(&out, &cap, &len, res);
                                        free(res);
                                    }
                                }
                                free(pat);
                            } else if (val) {
                                buf_append_str(&out, &cap, &len, val);
                            }
                            free(vname);
                        }
                    }
                    free(inner);
                }
                i = word[j] ? j + 1 : j;
                continue;
            }
            if (isalpha((unsigned char)word[i + 1]) || word[i + 1] == '_' || isdigit((unsigned char)word[i + 1])) {
                size_t start = i + 1;
                size_t j = start;
                while (word[j] && (isalnum((unsigned char)word[j]) || word[j] == '_')) {
                    j++;
                }
                size_t vlen = j - start;
                char vbuf[ES_MAX_NAME];
                char *vname = (vlen < sizeof(vbuf)) ? vbuf : malloc(vlen + 1);
                if (vname) {
                    memcpy(vname, word + start, vlen);
                    vname[vlen] = '\0';
                    if (strcmp(vname, "status") == 0) {
                        char num[32];
                        snprintf(num, sizeof(num), "%d", g_es.last_status);
                        buf_append_str(&out, &cap, &len, num);
                    } else {
                        char *val = es_get_var(vname);
                        if (val) {
                            buf_append_str(&out, &cap, &len, val);
                        }
                    }
                    if (vname != vbuf) free(vname);
                }
                i = j;
                continue;
            }
        }
        buf_append_ch(&out, &cap, &len, c);
        i++;
    }
    return out;
}

static int tokenize(const char *line, es_token *toks, int max_toks) {
    int count = 0;
    const char *p = line;
    while (*p && count < max_toks) {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') {
            p++;
        }
        if (!*p || *p == '#') {
            break;
        }
        if (strncmp(p, "2>&1", 4) == 0 && (p[4] == '\0' || isspace((unsigned char)p[4]) || p[4] == ';' || p[4] == '|' || p[4] == '&')) {
            toks[count++] = (es_token){ ES_TOK_REDIR_ERR2OUT, "2>&1" };
            p += 4;
            continue;
        }
        if (strncmp(p, "2>", 2) == 0) {
            toks[count++] = (es_token){ ES_TOK_REDIR_ERR, "2>" };
            p += 2;
            continue;
        }
        if (strncmp(p, ">>", 2) == 0) {
            toks[count++] = (es_token){ ES_TOK_REDIR_APP, ">>" };
            p += 2;
            continue;
        }
        if (strncmp(p, "&&", 2) == 0) {
            toks[count++] = (es_token){ ES_TOK_AND, "&&" };
            p += 2;
            continue;
        }
        if (strncmp(p, "||", 2) == 0) {
            toks[count++] = (es_token){ ES_TOK_OR, "||" };
            p += 2;
            continue;
        }
        if (*p == '|') { toks[count++] = (es_token){ ES_TOK_PIPE, "|" }; p++; continue; }
        if (p[0] == ';' && p[1] == ';') { toks[count++] = (es_token){ ES_TOK_WORD, strdup(";;") }; p += 2; continue; }
        if (*p == ';') { toks[count++] = (es_token){ ES_TOK_SEMI, ";" }; p++; continue; }
        if (*p == '&') { toks[count++] = (es_token){ ES_TOK_BG, "&" }; p++; continue; }
        if (strncmp(p, "<=", 2) == 0) { toks[count++] = (es_token){ ES_TOK_WORD, strdup("<=") }; p += 2; continue; }
        if (strncmp(p, ">=", 2) == 0) { toks[count++] = (es_token){ ES_TOK_WORD, strdup(">=") }; p += 2; continue; }
        if (*p == '<') { toks[count++] = (es_token){ ES_TOK_REDIR_IN, "<" }; p++; continue; }
        if (*p == '>') { toks[count++] = (es_token){ ES_TOK_REDIR_OUT, ">" }; p++; continue; }

        const char *start = p;
        int in_sq = 0, in_dq = 0, paren_d = 0;
        while (*p) {
            if (*p == '\\' && !in_sq && *(p + 1)) { p += 2; continue; }
            if (*p == '`' && !in_sq) {
                p++;
                while (*p && *p != '`') {
                    if (*p == '\\' && *(p + 1)) p += 2;
                    else p++;
                }
                if (*p == '`') p++;
                continue;
            }
            if (*p == '\'' && !in_dq) { in_sq = !in_sq; p++; continue; }
            if (*p == '"' && !in_sq) { in_dq = !in_dq; p++; continue; }
            if (!in_sq && !in_dq) {
                if (*p == '$' && *(p + 1) == '\'') {
                    p += 2;
                    while (*p && *p != '\'') {
                        if (*p == '\\' && *(p + 1)) p += 2;
                        else p++;
                    }
                    if (*p == '\'') p++;
                    continue;
                }
                if (*p == '$' && *(p + 1) == '(') { paren_d++; p += 2; continue; }
                if (*p == '(') { paren_d++; p++; continue; }
                if (paren_d > 0) {
                    if (*p == '(') paren_d++;
                    else if (*p == ')') paren_d--;
                    p++;
                    continue;
                }
                if (isspace((unsigned char)*p) || *p == '|' || *p == ';' || *p == '<' || *p == '>') {
                    break;
                }
                if (*p == '&') {
                    if (p[1] == '&') {
                        break;
                    }
                    int in_url = 0;
                    for (const char *u = start; u + 2 < p; u++) {
                        if (u[0] == ':' && u[1] == '/' && u[2] == '/') {
                            in_url = 1;
                            break;
                        }
                    }
                    if (!in_url) {
                        break;
                    }
                }
            }
            p++;
        }
        toks[count++] = (es_token){ ES_TOK_WORD, strndup(start, (size_t)(p - start)) };
    }
    return count;
}

static void free_tokens(es_token *toks, int count) {
    for (int i = 0; i < count; i++) {
        if (toks[i].type == ES_TOK_WORD) {
            free(toks[i].text);
        }
    }
}

static int has_glob_chars(const char *s) {
    int in_sq = 0, in_dq = 0;
    for (const char *p = s; *p; p++) {
        if (*p == '\\' && !in_sq && *(p + 1)) { p++; continue; }
        if (*p == '\'' && !in_dq) { in_sq = !in_sq; continue; }
        if (*p == '"' && !in_sq) { in_dq = !in_dq; continue; }
        if (!in_sq && !in_dq && (*p == '*' || *p == '?' || *p == '[')) {
            return 1;
        }
    }
    return 0;
}

static void free_cmd(es_cmd *cmd) {
    for (int i = 0; i < cmd->argc; i++) {
        free(cmd->argv[i]);
    }
    free(cmd->in_file);
    free(cmd->out_file);
    free(cmd->err_file);
}

static int apply_redirs(es_cmd *cmd) {
    if (cmd->in_file) {
        int fd = open(cmd->in_file, O_RDONLY);
        if (fd < 0) {
            fprintf(stderr, "%s: %s: %s\n", ES_NAME, cmd->in_file, strerror(errno));
            return -1;
        }
        dup2(fd, STDIN_FILENO);
        close(fd);
    }
    if (cmd->out_file) {
        int fd = open(cmd->out_file, O_WRONLY | O_CREAT | (cmd->out_append ? O_APPEND : O_TRUNC), 0644);
        if (fd < 0) {
            fprintf(stderr, "%s: %s: %s\n", ES_NAME, cmd->out_file, strerror(errno));
            return -1;
        }
        dup2(fd, STDOUT_FILENO);
        close(fd);
    }
    if (cmd->err_file) {
        int fd = open(cmd->err_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) {
            fprintf(stderr, "%s: %s: %s\n", ES_NAME, cmd->err_file, strerror(errno));
            return -1;
        }
        dup2(fd, STDERR_FILENO);
        close(fd);
    }
    if (cmd->err_to_out) {
        dup2(STDOUT_FILENO, STDERR_FILENO);
    }
    return 0;
}

static int is_valid_var_name(const char *s) {
    if (!s || (!isalpha((unsigned char)*s) && *s != '_')) {
        return 0;
    }
    for (const char *p = s + 1; *p; p++) {
        if (!isalnum((unsigned char)*p) && *p != '_') {
            return 0;
        }
    }
    return 1;
}

static int try_bare_assignment(es_cmd *cmd) {
    if (cmd->argc < 1) {
        return 0;
    }
    for (int i = 0; i < cmd->argc; i++) {
        char *eq = strchr(cmd->argv[i], '=');
        if (!eq) {
            return 0;
        }
        *eq = '\0';
        int ok = is_valid_var_name(cmd->argv[i]);
        *eq = '=';
        if (!ok) {
            return 0;
        }
    }
    for (int i = 0; i < cmd->argc; i++) {
        char *eq = strchr(cmd->argv[i], '=');
        *eq = '\0';
        es_set_var(cmd->argv[i], eq + 1, 0);
        *eq = '=';
    }
    g_es.last_status = ES_EXIT_OK;
    return 1;
}

static int run_function(const char *body, int argc, char **argv) {
    char *saved_vals[16];
    memset(saved_vals, 0, sizeof(saved_vals));
    char *old_argv = es_get_var("argv");
    char *saved_argv = old_argv ? strdup(old_argv) : NULL;
    char *old_sharp = es_get_var("#");
    char *saved_sharp = old_sharp ? strdup(old_sharp) : NULL;
    char *old_at = es_get_var("@");
    char *saved_at = old_at ? strdup(old_at) : NULL;
    char *old_star = es_get_var("*");
    char *saved_star = old_star ? strdup(old_star) : NULL;
    char sharp_buf[32];
    snprintf(sharp_buf, sizeof(sharp_buf), "%d", argc > 1 ? argc - 1 : 0);
    es_set_var("#", sharp_buf, 0);
    if (argc > 1) {
        char *joined = join_args(argc, argv, 1);
        es_set_var("argv", joined, 0);
        es_set_var("@", joined, 0);
        es_set_var("*", joined, 0);
        free(joined);
    } else {
        es_unset_var("argv");
        es_unset_var("@");
        es_unset_var("*");
    }
    for (int i = 1; i < 10; i++) {
        char k[4];
        snprintf(k, sizeof(k), "%d", i);
        char *old = es_get_var(k);
        if (old) {
            saved_vals[i] = strdup(old);
        }
        if (i < argc) {
            es_set_var(k, argv[i], 0);
        } else {
            es_unset_var(k);
        }
    }
    int saved_ret = g_es.returning;
    int saved_rc = g_es.return_code;
    g_es.returning = 0;
    int status = es_exec_line(body);
    if (g_es.returning) {
        status = g_es.return_code;
    }
    g_es.returning = saved_ret;
    g_es.return_code = saved_rc;
    if (saved_argv) { es_set_var("argv", saved_argv, 0); free(saved_argv); } else { es_unset_var("argv"); }
    if (saved_sharp) { es_set_var("#", saved_sharp, 0); free(saved_sharp); } else { es_unset_var("#"); }
    if (saved_at) { es_set_var("@", saved_at, 0); free(saved_at); } else { es_unset_var("@"); }
    if (saved_star) { es_set_var("*", saved_star, 0); free(saved_star); } else { es_unset_var("*"); }
    for (int i = 1; i < 10; i++) {
        char k[4];
        snprintf(k, sizeof(k), "%d", i);
        if (saved_vals[i]) {
            es_set_var(k, saved_vals[i], 0);
            free(saved_vals[i]);
        } else {
            es_unset_var(k);
        }
    }
    return status;
}

static int exec_single_external(es_cmd *cmd) {
    if (cmd->argc == 0) {
        return ES_EXIT_OK;
    }
    char *path = es_find_in_path(cmd->argv[0]);
    if (!path) {
        fprintf(stderr, "%s: command not found: %s\n", ES_NAME, cmd->argv[0]);
        return ES_EXIT_NOT_FOUND;
    }
    execv(path, cmd->argv);
    fprintf(stderr, "%s: %s: %s\n", ES_NAME, cmd->argv[0], strerror(errno));
    free(path);
    return ES_EXIT_NOT_EXEC;
}

static int parse_pipeline_cmds(es_token *toks, int start, int end, es_cmd *cmds, int *cmd_count) {
    *cmd_count = 0;
    int i = start;
    while (i < end && *cmd_count < ES_MAX_CMDS) {
        es_cmd *c = &cmds[*cmd_count];
        memset(c, 0, sizeof(*c));
        while (i < end && toks[i].type != ES_TOK_PIPE) {
            if (toks[i].type == ES_TOK_REDIR_IN && i + 1 < end) {
                free(c->in_file);
                c->in_file = es_expand_word(toks[++i].text);
            } else if (toks[i].type == ES_TOK_REDIR_OUT && i + 1 < end) {
                free(c->out_file);
                c->out_file = es_expand_word(toks[++i].text);
                c->out_append = 0;
            } else if (toks[i].type == ES_TOK_REDIR_APP && i + 1 < end) {
                free(c->out_file);
                c->out_file = es_expand_word(toks[++i].text);
                c->out_append = 1;
            } else if (toks[i].type == ES_TOK_REDIR_ERR && i + 1 < end) {
                free(c->err_file);
                c->err_file = es_expand_word(toks[++i].text);
            } else if (toks[i].type == ES_TOK_REDIR_ERR2OUT) {
                c->err_to_out = 1;
            } else if (toks[i].type == ES_TOK_WORD) {
                const char *raw = toks[i].text;
                char *exp = es_expand_word(raw);
                if (has_glob_chars(raw)) {
                    glob_t g;
                    if (glob(exp, 0, NULL, &g) == 0) {
                        for (size_t k = 0; k < g.gl_pathc && c->argc + 1 < ES_MAX_ARGS; k++) {
                            c->argv[c->argc++] = strdup(g.gl_pathv[k]);
                        }
                        globfree(&g);
                        free(exp);
                        i++;
                        continue;
                    }
                    globfree(&g);
                }
                if (strcmp(raw, "$argv") == 0 || strcmp(raw, "${argv}") == 0) {
                    char *sp = exp;
                    while (*sp) {
                        while (*sp == ' ' || *sp == '\t' || *sp == '\n') sp++;
                        if (!*sp) break;
                        char *st_w = sp;
                        while (*sp && *sp != ' ' && *sp != '\t' && *sp != '\n') sp++;
                        if (c->argc + 1 < ES_MAX_ARGS) {
                            c->argv[c->argc++] = strndup(st_w, (size_t)(sp - st_w));
                        }
                    }
                    free(exp);
                } else if (c->argc + 1 < ES_MAX_ARGS) {
                    c->argv[c->argc++] = exp;
                } else {
                    free(exp);
                }
            }
            i++;
        }
        c->argv[c->argc] = NULL;
        (*cmd_count)++;
        if (i < end && toks[i].type == ES_TOK_PIPE) {
            i++;
        }
    }
    return 0;
}

static int es_eval_cmp_values(const char *a, const char *op, const char *b) {
    char *ea = NULL;
    char *eb = NULL;
    long long na = strtoll(a, &ea, 0);
    long long nb = strtoll(b, &eb, 0);
    int a_num = (a[0] != '\0' && ea && *ea == '\0');
    int b_num = (b[0] != '\0' && eb && *eb == '\0');
    if (strcmp(op, "==") == 0) {
        return (a_num && b_num) ? (na == nb) : (strcmp(a, b) == 0);
    }
    if (strcmp(op, "<=") == 0) {
        return (a_num && b_num) ? (na <= nb) : (strcmp(a, b) <= 0);
    }
    if (strcmp(op, ">=") == 0) {
        return (a_num && b_num) ? (na >= nb) : (strcmp(a, b) >= 0);
    }
    return 0;
}

static char *es_trim_dup_range(const char *start, const char *end) {
    while (start < end && (*start == ' ' || *start == '\t')) start++;
    while (end > start && (end[-1] == ' ' || end[-1] == '\t')) end--;
    return strndup(start, (size_t)(end - start));
}

static int es_try_exec_cmp_tokens(es_token *toks, int start, int end, int *out_status) {
    if (end - start == 3 &&
        toks[start].type == ES_TOK_WORD &&
        toks[start + 1].type == ES_TOK_WORD &&
        toks[start + 2].type == ES_TOK_WORD) {
        const char *op = toks[start + 1].text;
        if (strcmp(op, "==") == 0 || strcmp(op, "<=") == 0 || strcmp(op, ">=") == 0) {
            char *a = es_expand_word(toks[start].text);
            char *b = es_expand_word(toks[start + 2].text);
            int res = es_eval_cmp_values(a, op, b);
            free(a);
            free(b);
            *out_status = res ? ES_EXIT_OK : ES_EXIT_FAIL;
            return 1;
        }
    }
    if (end - start == 1 && toks[start].type == ES_TOK_WORD) {
        const char *raw = toks[start].text;
        const char *s = raw;
        size_t slen = strlen(s);
        char *inner = NULL;
        if (slen >= 2 && s[0] == '(' && s[slen - 1] == ')') {
            inner = strndup(s + 1, slen - 2);
            s = inner;
        }
        const char *op_pos = NULL;
        const char *op = NULL;
        int in_sq = 0;
        int in_dq = 0;
        for (const char *p = s; *p; p++) {
            if (*p == '\\' && !in_sq && p[1]) { p++; continue; }
            if (*p == '\'' && !in_dq) { in_sq = !in_sq; continue; }
            if (*p == '"' && !in_sq) { in_dq = !in_dq; continue; }
            if (!in_sq && !in_dq) {
                if (strncmp(p, "==", 2) == 0) { op_pos = p; op = "=="; break; }
                if (strncmp(p, "<=", 2) == 0) { op_pos = p; op = "<="; break; }
                if (strncmp(p, ">=", 2) == 0) { op_pos = p; op = ">="; break; }
            }
        }
        if (op_pos && op_pos > s && op_pos[2] != '\0') {
            char *lraw = es_trim_dup_range(s, op_pos);
            char *rraw = es_trim_dup_range(op_pos + 2, op_pos + 2 + strlen(op_pos + 2));
            if (lraw[0] && rraw[0]) {
                char *a = es_expand_word(lraw);
                char *b = es_expand_word(rraw);
                int res = es_eval_cmp_values(a, op, b);
                free(a);
                free(b);
                free(lraw);
                free(rraw);
                free(inner);
                *out_status = res ? ES_EXIT_OK : ES_EXIT_FAIL;
                return 1;
            }
            free(lraw);
            free(rraw);
        }
        free(inner);
    }
    return 0;
}

static int exec_pipeline(es_token *toks, int start, int end, int bg, const char *raw_cmd) {
    if (!bg) {
        int cmp_status = 0;
        if (es_try_exec_cmp_tokens(toks, start, end, &cmp_status)) {
            g_es.last_status = cmp_status;
            return cmp_status;
        }
    }
    es_cmd cmds[ES_MAX_CMDS];
    int ncmds = 0;
    parse_pipeline_cmds(toks, start, end, cmds, &ncmds);
    if (ncmds == 0) {
        return ES_EXIT_OK;
    }

    if (ncmds == 1 && !bg) {
        es_cmd *c = &cmds[0];
        if (c->argc == 0) {
            free_cmd(c);
            return ES_EXIT_OK;
        }
        if (g_es.depth < ES_MAX_DEPTH) {
            char *al = es_get_alias(c->argv[0]);
            if (al) {
                char name[ES_MAX_NAME];
                snprintf(name, sizeof(name), "%s", c->argv[0]);
                char *al_copy = strdup(al);
                char expanded[ES_MAX_CMD];
                snprintf(expanded, sizeof(expanded), "%s", al_copy);
                for (int i = 1; i < c->argc; i++) {
                    strncat(expanded, " ", sizeof(expanded) - strlen(expanded) - 1);
                    strncat(expanded, c->argv[i], sizeof(expanded) - strlen(expanded) - 1);
                }
                free_cmd(c);
                es_unset_alias(name);
                g_es.depth++;
                int rc = es_exec_line(expanded);
                g_es.depth--;
                es_set_alias(name, al_copy);
                free(al_copy);
                return rc;
            }
        }
        if (try_bare_assignment(c)) {
            free_cmd(c);
            return ES_EXIT_OK;
        }
        char *fn = es_get_func(c->argv[0]);
        if (fn && g_es.depth < ES_MAX_DEPTH) {
            g_es.depth++;
            int rc = run_function(fn, c->argc, c->argv);
            g_es.depth--;
            free_cmd(c);
            return rc;
        }
        if (c->argc == 1 && c->argv[0][0] == '/') {
            struct stat dst;
            if (stat(c->argv[0], &dst) == 0 && S_ISDIR(dst.st_mode)) {
                int rc = (cd_to(c->argv[0]) == 0) ? ES_EXIT_OK : ES_EXIT_FAIL;
                if (rc == ES_EXIT_OK) {
                    es_maybe_auto_ls();
                }
                free_cmd(c);
                return rc;
            }
        }
        if (es_is_builtin(c->argv[0])) {
            int saved_in = dup(STDIN_FILENO);
            int saved_out = dup(STDOUT_FILENO);
            int saved_err = dup(STDERR_FILENO);
            int rc = (apply_redirs(c) == 0) ? es_run_builtin(c->argc, c->argv) : ES_EXIT_FAIL;
            dup2(saved_in, STDIN_FILENO);
            dup2(saved_out, STDOUT_FILENO);
            dup2(saved_err, STDERR_FILENO);
            close(saved_in);
            close(saved_out);
            close(saved_err);
            free_cmd(c);
            return rc;
        }
    }

    if (g_es.reloading_config) {
        for (int i = 0; i < ncmds; i++) {
            free_cmd(&cmds[i]);
        }
        return ES_EXIT_OK;
    }

    int prev_fd = -1;
    pid_t pids[ES_MAX_CMDS];
    for (int i = 0; i < ncmds; i++) {
        int pfd[2] = { -1, -1 };
        if (i < ncmds - 1 && pipe(pfd) != 0) {
            perror("pipe");
            break;
        }
        pid_t pid = fork();
        if (pid == 0) {
            if (g_es.interactive) {
                signal(SIGINT, SIG_DFL);
                signal(SIGQUIT, SIG_DFL);
                signal(SIGTSTP, SIG_DFL);
                signal(SIGTTOU, SIG_DFL);
                signal(SIGTTIN, SIG_DFL);
            }
            if (prev_fd != -1) {
                dup2(prev_fd, STDIN_FILENO);
                close(prev_fd);
            }
            if (pfd[1] != -1) {
                close(pfd[0]);
                dup2(pfd[1], STDOUT_FILENO);
                close(pfd[1]);
            }
            if (apply_redirs(&cmds[i]) != 0) {
                _exit(ES_EXIT_FAIL);
            }
            while (cmds[i].argc > 1) {
                char *eq = strchr(cmds[i].argv[0], '=');
                if (!eq || eq == cmds[i].argv[0]) break;
                int valid_id = es_bash_is_ident_start(cmds[i].argv[0][0]);
                for (char *q = cmds[i].argv[0] + 1; q < eq && valid_id; q++) {
                    if (!es_bash_is_ident_char(*q)) valid_id = 0;
                }
                if (!valid_id) break;
                *eq = '\0';
                setenv(cmds[i].argv[0], eq + 1, 1);
                es_set_var(cmds[i].argv[0], eq + 1, 1);
                *eq = '=';
                free(cmds[i].argv[0]);
                for (int k = 1; k < cmds[i].argc; k++) {
                    cmds[i].argv[k - 1] = cmds[i].argv[k];
                }
                cmds[i].argc--;
                cmds[i].argv[cmds[i].argc] = NULL;
            }
            if (cmds[i].argc > 0 && g_es.depth < ES_MAX_DEPTH) {
                char *al = es_get_alias(cmds[i].argv[0]);
                if (al) {
                    char name[ES_MAX_NAME];
                    snprintf(name, sizeof(name), "%s", cmds[i].argv[0]);
                    char *al_copy = strdup(al);
                    char expanded[ES_MAX_CMD];
                    snprintf(expanded, sizeof(expanded), "%s", al_copy);
                    for (int k = 1; k < cmds[i].argc; k++) {
                        strncat(expanded, " ", sizeof(expanded) - strlen(expanded) - 1);
                        strncat(expanded, cmds[i].argv[k], sizeof(expanded) - strlen(expanded) - 1);
                    }
                    es_unset_alias(name);
                    g_es.depth++;
                    int rc = es_exec_line(expanded);
                    g_es.depth--;
                    free(al_copy);
                    fflush(stdout);
                    _exit(rc);
                }
            }
            if (es_is_builtin(cmds[i].argv[0])) {
                int rc = es_run_builtin(cmds[i].argc, cmds[i].argv);
                fflush(stdout);
                _exit(rc);
            }
            char *fn = es_get_func(cmds[i].argv[0]);
            if (fn) {
                int rc = run_function(fn, cmds[i].argc, cmds[i].argv);
                fflush(stdout);
                _exit(rc);
            }
            _exit(exec_single_external(&cmds[i]));
        }
        pids[i] = pid;
        if (prev_fd != -1) {
            close(prev_fd);
        }
        if (pfd[1] != -1) {
            close(pfd[1]);
        }
        prev_fd = pfd[0];
    }

    int status = 0;
    if (bg) {
        es_add_job(pids[ncmds - 1], raw_cmd);
        status = ES_EXIT_OK;
    } else {
        for (int i = 0; i < ncmds; i++) {
            int st = 0;
            if (es_waitpid_retry(pids[i], &st, 0) < 0) continue;
            if (i == ncmds - 1) {
                if (WIFEXITED(st)) {
                    status = WEXITSTATUS(st);
                } else if (WIFSIGNALED(st)) {
                    status = 128 + WTERMSIG(st);
                }
            }
        }
    }
    for (int i = 0; i < ncmds; i++) {
        free_cmd(&cmds[i]);
    }
    return status;
}

static int is_kw(const char *s, const char *kw) {
    return strcmp(s, kw) == 0;
}

static int es_tok_is_header_dot(const es_token *tok) {
    if (tok->type != ES_TOK_WORD || !tok->text) {
        return 0;
    }
    return strcmp(tok->text, ".") == 0;
}

static int es_tok_ends_with_dot(const es_token *tok) {
    if (tok->type != ES_TOK_WORD || !tok->text) {
        return 0;
    }
    size_t l = strlen(tok->text);
    if (l >= 2 && tok->text[l - 1] == '.' && tok->text[l - 2] != '.' && tok->text[l - 2] != '/') {
        return 1;
    }
    return 0;
}

static char *es_join_toks_trim_dot(es_token *toks, int a, int b) {
    size_t cap = 64;
    size_t len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    for (int i = a; i < b; i++) {
        if (i > a) {
            buf_append_ch(&out, &cap, &len, ' ');
        }
        const char *t = toks[i].text;
        size_t tl = strlen(t);
        if (i == b - 1 && es_tok_ends_with_dot(&toks[i]) && tl > 0) {
            tl--;
        }
        for (size_t k = 0; k < tl; k++) {
            buf_append_ch(&out, &cap, &len, t[k]);
        }
    }
    return out;
}

static char *join_toks(es_token *toks, int a, int b) {
    size_t cap = 64;
    size_t len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    for (int i = a; i < b; i++) {
        if (i > a) {
            buf_append_ch(&out, &cap, &len, ' ');
        }
        buf_append_str(&out, &cap, &len, toks[i].text);
    }
    return out;
}

static int exec_tokens_range(es_token *toks, int start, int end, const char *raw_line) {
    int i = start;
    int last_op = ES_TOK_SEMI;
    int status = g_es.last_status;

    while (i < end && !g_es.should_exit) {
        while (i < end && toks[i].type == ES_TOK_SEMI) {
            i++;
        }
        if (i >= end) {
            break;
        }
        if (toks[i].type == ES_TOK_WORD && is_kw(toks[i].text, "if")) {
            int cond_start = i + 1;
            int cond_end = cond_start;
            int had_dot = 0;
            while (cond_end < end && toks[cond_end].type != ES_TOK_SEMI &&
                   !(toks[cond_end].type == ES_TOK_WORD && is_kw(toks[cond_end].text, "then"))) {
                if (es_tok_is_header_dot(&toks[cond_end])) {
                    had_dot = 1;
                    break;
                }
                if (es_tok_ends_with_dot(&toks[cond_end])) {
                    cond_end++;
                    had_dot = 1;
                    break;
                }
                cond_end++;
            }
            int body_start = cond_end;
            while (body_start < end && (toks[body_start].type == ES_TOK_SEMI || is_kw(toks[body_start].text, "then") || es_tok_is_header_dot(&toks[body_start]))) {
                body_start++;
            }
            int depth = 1, else_pos = -1, end_pos = end;
            int elif_pos[32];
            int elif_cnt = 0;
            for (int k = body_start; k < end; k++) {
                if (toks[k].type == ES_TOK_WORD) {
                    if (is_kw(toks[k].text, "if") || is_kw(toks[k].text, "for") ||
                        is_kw(toks[k].text, "while") || is_kw(toks[k].text, "until") || is_kw(toks[k].text, "loop") ||
                        is_kw(toks[k].text, "case") || is_kw(toks[k].text, "fn") ||
                        is_kw(toks[k].text, "function")) {
                        depth++;
                    } else if (is_kw(toks[k].text, "elif") && depth == 1 && else_pos == -1 && elif_cnt < 32) {
                        elif_pos[elif_cnt++] = k;
                    } else if ((is_kw(toks[k].text, "else") || is_kw(toks[k].text, "else.")) && depth == 1 && else_pos == -1) {
                        else_pos = k;
                    } else if (is_kw(toks[k].text, "end") || is_kw(toks[k].text, "fi") ||
                               is_kw(toks[k].text, "done") || is_kw(toks[k].text, "esac")) {
                        depth--;
                        if (depth == 0) {
                            end_pos = k;
                            break;
                        }
                    }
                }
            }
            int matched_branch = 0;
            char *cond_s = had_dot ? es_join_toks_trim_dot(toks, cond_start, cond_end) : join_toks(toks, cond_start, cond_end);
            int cstat = es_exec_line(cond_s);
            free(cond_s);
            if (cstat == 0) {
                int bend = elif_cnt > 0 ? elif_pos[0] : (else_pos != -1 ? else_pos : end_pos);
                status = exec_tokens_range(toks, body_start, bend, raw_line);
                matched_branch = 1;
            }
            for (int ei = 0; !matched_branch && ei < elif_cnt; ei++) {
                int ec_start = elif_pos[ei] + 1;
                int ec_end = ec_start;
                int e_dot = 0;
                int ec_limit = (ei + 1 < elif_cnt) ? elif_pos[ei + 1] : (else_pos != -1 ? else_pos : end_pos);
                while (ec_end < ec_limit && toks[ec_end].type != ES_TOK_SEMI &&
                       !(toks[ec_end].type == ES_TOK_WORD && is_kw(toks[ec_end].text, "then"))) {
                    if (es_tok_is_header_dot(&toks[ec_end])) { e_dot = 1; break; }
                    if (es_tok_ends_with_dot(&toks[ec_end])) { ec_end++; e_dot = 1; break; }
                    ec_end++;
                }
                int eb_start = ec_end;
                while (eb_start < ec_limit && (toks[eb_start].type == ES_TOK_SEMI || is_kw(toks[eb_start].text, "then") || es_tok_is_header_dot(&toks[eb_start]))) {
                    eb_start++;
                }
                char *econd = e_dot ? es_join_toks_trim_dot(toks, ec_start, ec_end) : join_toks(toks, ec_start, ec_end);
                int ecstat = es_exec_line(econd);
                free(econd);
                if (ecstat == 0) {
                    status = exec_tokens_range(toks, eb_start, ec_limit, raw_line);
                    matched_branch = 1;
                }
            }
            if (!matched_branch && else_pos != -1) {
                int ebody = else_pos + 1;
                if (ebody < end_pos && (toks[ebody].type == ES_TOK_SEMI || es_tok_is_header_dot(&toks[ebody]))) {
                    ebody++;
                }
                status = exec_tokens_range(toks, ebody, end_pos, raw_line);
            }
            g_es.last_status = status;
            i = end_pos < end ? end_pos + 1 : end;
            continue;
        }
        if (toks[i].type == ES_TOK_WORD && is_kw(toks[i].text, "for") && i + 3 < end && is_kw(toks[i + 2].text, "in")) {
            char *var_name = toks[i + 1].text;
            int list_start = i + 3;
            int list_end = list_start;
            int had_dot = 0;
            while (list_end < end && toks[list_end].type != ES_TOK_SEMI &&
                   !(toks[list_end].type == ES_TOK_WORD && is_kw(toks[list_end].text, "do"))) {
                if (es_tok_is_header_dot(&toks[list_end])) {
                    had_dot = 1;
                    break;
                }
                if (es_tok_ends_with_dot(&toks[list_end])) {
                    list_end++;
                    had_dot = 1;
                    break;
                }
                list_end++;
            }
            int body_start = list_end;
            while (body_start < end && (toks[body_start].type == ES_TOK_SEMI || is_kw(toks[body_start].text, "do") || es_tok_is_header_dot(&toks[body_start]))) {
                body_start++;
            }
            int depth = 1, end_pos = end;
            for (int k = body_start; k < end; k++) {
                if (toks[k].type == ES_TOK_WORD) {
                    if (is_kw(toks[k].text, "if") || is_kw(toks[k].text, "for") ||
                        is_kw(toks[k].text, "while") || is_kw(toks[k].text, "loop") || is_kw(toks[k].text, "fn") ||
                        is_kw(toks[k].text, "function")) {
                        depth++;
                    } else if (is_kw(toks[k].text, "end") || is_kw(toks[k].text, "done")) {
                        depth--;
                        if (depth == 0) {
                            end_pos = k;
                            break;
                        }
                    }
                }
            }
            for (int k = list_start; k < list_end && !g_es.should_exit; k++) {
                char *raw_item = NULL;
                if (had_dot && k == list_end - 1 && es_tok_ends_with_dot(&toks[k])) {
                    raw_item = strndup(toks[k].text, strlen(toks[k].text) - 1);
                }
                char *val = es_expand_word(raw_item ? raw_item : toks[k].text);
                free(raw_item);
                es_set_var(var_name, val, 0);
                free(val);
                status = exec_tokens_range(toks, body_start, end_pos, raw_line);
                g_es.last_status = status;
            }
            i = end_pos < end ? end_pos + 1 : end;
            continue;
        }
        if (toks[i].type == ES_TOK_WORD && is_kw(toks[i].text, "while")) {
            int cond_start = i + 1;
            int cond_end = cond_start;
            int had_dot = 0;
            while (cond_end < end && toks[cond_end].type != ES_TOK_SEMI &&
                   !(toks[cond_end].type == ES_TOK_WORD && is_kw(toks[cond_end].text, "do"))) {
                if (es_tok_is_header_dot(&toks[cond_end])) {
                    had_dot = 1;
                    break;
                }
                if (es_tok_ends_with_dot(&toks[cond_end])) {
                    cond_end++;
                    had_dot = 1;
                    break;
                }
                cond_end++;
            }
            int body_start = cond_end;
            while (body_start < end && (toks[body_start].type == ES_TOK_SEMI || is_kw(toks[body_start].text, "do") || es_tok_is_header_dot(&toks[body_start]))) {
                body_start++;
            }
            int depth = 1, end_pos = end;
            for (int k = body_start; k < end; k++) {
                if (toks[k].type == ES_TOK_WORD) {
                    if (is_kw(toks[k].text, "if") || is_kw(toks[k].text, "for") ||
                        is_kw(toks[k].text, "while") || is_kw(toks[k].text, "loop") || is_kw(toks[k].text, "fn") ||
                        is_kw(toks[k].text, "function")) {
                        depth++;
                    } else if (is_kw(toks[k].text, "end") || is_kw(toks[k].text, "done")) {
                        depth--;
                        if (depth == 0) {
                            end_pos = k;
                            break;
                        }
                    }
                }
            }
            char *cond_s = had_dot ? es_join_toks_trim_dot(toks, cond_start, cond_end) : join_toks(toks, cond_start, cond_end);
            while (!g_es.should_exit && es_exec_line(cond_s) == 0) {
                status = exec_tokens_range(toks, body_start, end_pos, raw_line);
                g_es.last_status = status;
            }
            free(cond_s);
            i = end_pos < end ? end_pos + 1 : end;
            continue;
        }
        if (toks[i].type == ES_TOK_WORD && is_kw(toks[i].text, "until")) {
            int cond_start = i + 1;
            int cond_end = cond_start;
            int had_dot = 0;
            while (cond_end < end && toks[cond_end].type != ES_TOK_SEMI &&
                   !(toks[cond_end].type == ES_TOK_WORD && is_kw(toks[cond_end].text, "do"))) {
                if (es_tok_is_header_dot(&toks[cond_end])) { had_dot = 1; break; }
                if (es_tok_ends_with_dot(&toks[cond_end])) { cond_end++; had_dot = 1; break; }
                cond_end++;
            }
            int body_start = cond_end;
            while (body_start < end && (toks[body_start].type == ES_TOK_SEMI || is_kw(toks[body_start].text, "do") || es_tok_is_header_dot(&toks[body_start]))) {
                body_start++;
            }
            int depth = 1, end_pos = end;
            for (int k = body_start; k < end; k++) {
                if (toks[k].type == ES_TOK_WORD) {
                    if (is_kw(toks[k].text, "if") || is_kw(toks[k].text, "for") ||
                        is_kw(toks[k].text, "while") || is_kw(toks[k].text, "until") || is_kw(toks[k].text, "loop") ||
                        is_kw(toks[k].text, "case") || is_kw(toks[k].text, "fn") ||
                        is_kw(toks[k].text, "function")) {
                        depth++;
                    } else if (is_kw(toks[k].text, "end") || is_kw(toks[k].text, "done") ||
                               is_kw(toks[k].text, "fi") || is_kw(toks[k].text, "esac")) {
                        depth--;
                        if (depth == 0) {
                            end_pos = k;
                            break;
                        }
                    }
                }
            }
            char *cond_s = had_dot ? es_join_toks_trim_dot(toks, cond_start, cond_end) : join_toks(toks, cond_start, cond_end);
            while (!g_es.should_exit && es_exec_line(cond_s) != 0) {
                status = exec_tokens_range(toks, body_start, end_pos, raw_line);
                g_es.last_status = status;
            }
            free(cond_s);
            i = end_pos < end ? end_pos + 1 : end;
            continue;
        }
        if (toks[i].type == ES_TOK_WORD && is_kw(toks[i].text, "loop")) {
            int arg_start = i + 1;
            int arg_end = arg_start;
            int had_dot = 0;
            while (arg_end < end && toks[arg_end].type != ES_TOK_SEMI &&
                   !(toks[arg_end].type == ES_TOK_WORD && is_kw(toks[arg_end].text, "do"))) {
                if (es_tok_is_header_dot(&toks[arg_end])) {
                    had_dot = 1;
                    break;
                }
                if (es_tok_ends_with_dot(&toks[arg_end])) {
                    arg_end++;
                    had_dot = 1;
                    break;
                }
                arg_end++;
            }
            int body_start = arg_end;
            while (body_start < end && (toks[body_start].type == ES_TOK_SEMI || is_kw(toks[body_start].text, "do") || es_tok_is_header_dot(&toks[body_start]))) {
                body_start++;
            }
            int depth = 1, end_pos = end;
            for (int k = body_start; k < end; k++) {
                if (toks[k].type == ES_TOK_WORD) {
                    if (is_kw(toks[k].text, "if") || is_kw(toks[k].text, "for") ||
                        is_kw(toks[k].text, "while") || is_kw(toks[k].text, "until") ||
                        is_kw(toks[k].text, "loop") || is_kw(toks[k].text, "case") ||
                        is_kw(toks[k].text, "fn") || is_kw(toks[k].text, "function")) {
                        depth++;
                    } else if (is_kw(toks[k].text, "end") || is_kw(toks[k].text, "done") ||
                               is_kw(toks[k].text, "fi") || is_kw(toks[k].text, "esac")) {
                        depth--;
                        if (depth == 0) {
                            end_pos = k;
                            break;
                        }
                    }
                }
            }
            if (arg_end - arg_start != 1) {
                fprintf(stderr, "es: loop requires exactly one numeric argument\n");
                status = ES_EXIT_SYNTAX;
                g_es.last_status = status;
                i = end_pos < end ? end_pos + 1 : end;
                continue;
            }
            char *raw_cnt = had_dot ? es_join_toks_trim_dot(toks, arg_start, arg_end) : strdup(toks[arg_start].text);
            char *val = es_expand_word(raw_cnt);
            free(raw_cnt);
            char *ep = NULL;
            errno = 0;
            long long count = val && val[0] ? strtoll(val, &ep, 10) : -1;
            if (!val || val[0] == '\0' || !ep || *ep != '\0' || errno == ERANGE || count < 0) {
                fprintf(stderr, "es: loop: invalid count '%s'\n", val ? val : "");
                free(val);
                status = ES_EXIT_SYNTAX;
                g_es.last_status = status;
                i = end_pos < end ? end_pos + 1 : end;
                continue;
            }
            free(val);
            if (body_start < end_pos) {
                for (long long n = 0; n < count; n++) {
                    if (g_es.should_exit || g_es.returning) break;
                    status = exec_tokens_range(toks, body_start, end_pos, raw_line);
                    g_es.last_status = status;
                }
            }
            i = end_pos < end ? end_pos + 1 : end;
            continue;
        }
        if (toks[i].type == ES_TOK_WORD && is_kw(toks[i].text, "case") && i + 2 < end) {
            char *cval = es_expand_word(toks[i + 1].text);
            int k = i + 2;
            while (k < end && toks[k].type == ES_TOK_SEMI) k++;
            if (k < end && toks[k].type == ES_TOK_WORD && is_kw(toks[k].text, "in")) k++;
            while (k < end && toks[k].type == ES_TOK_SEMI) k++;
            int depth = 1, end_pos = end;
            for (int m = k; m < end; m++) {
                if (toks[m].type == ES_TOK_WORD) {
                    if (is_kw(toks[m].text, "case")) depth++;
                    else if (is_kw(toks[m].text, "esac")) {
                        depth--;
                        if (depth == 0) { end_pos = m; break; }
                    }
                }
            }
            int matched = 0;
            while (k < end_pos) {
                while (k < end_pos && (toks[k].type == ES_TOK_SEMI || (toks[k].type == ES_TOK_WORD && strcmp(toks[k].text, ";;") == 0))) k++;
                if (k >= end_pos) break;
                int pat_start = k;
                int pat_end = -1;
                int rparen_inline = 0;
                while (k < end_pos) {
                    if (toks[k].type == ES_TOK_WORD && toks[k].text) {
                        size_t tl = strlen(toks[k].text);
                        if (strcmp(toks[k].text, ")") == 0) {
                            pat_end = k;
                            k++;
                            break;
                        }
                        if (tl > 0 && toks[k].text[tl - 1] == ')') {
                            pat_end = k + 1;
                            rparen_inline = 1;
                            k++;
                            break;
                        }
                    }
                    k++;
                }
                if (pat_end == -1) break;
                int bstart = k;
                int cdepth = 0;
                while (k < end_pos) {
                    if (toks[k].type == ES_TOK_WORD) {
                        if (is_kw(toks[k].text, "case")) cdepth++;
                        else if (is_kw(toks[k].text, "esac") && cdepth > 0) cdepth--;
                        else if (strcmp(toks[k].text, ";;") == 0 && cdepth == 0) break;
                    }
                    k++;
                }
                int bend = k;
                if (k < end_pos && toks[k].type == ES_TOK_WORD && strcmp(toks[k].text, ";;") == 0) k++;
                if (!matched) {
                    for (int p = pat_start; p < pat_end; p++) {
                        if (toks[p].type != ES_TOK_WORD || !toks[p].text) continue;
                        size_t pl = strlen(toks[p].text);
                        if (rparen_inline && p == pat_end - 1 && pl > 0 && toks[p].text[pl - 1] == ')') pl--;
                        if (pl == 0) continue;
                        char *raw_pat = strndup(toks[p].text, pl);
                        char *pat = es_expand_word(raw_pat);
                        free(raw_pat);
                        if (pat && fnmatch(pat, cval ? cval : "", 0) == 0) {
                            matched = 1;
                        }
                        free(pat);
                        if (matched) break;
                    }
                    if (matched) {
                        status = exec_tokens_range(toks, bstart, bend, raw_line);
                        g_es.last_status = status;
                    }
                }
            }
            free(cval);
            i = end_pos < end ? end_pos + 1 : end;
            continue;
        }
        if (toks[i].type == ES_TOK_WORD && (is_kw(toks[i].text, "fn") || is_kw(toks[i].text, "function")) && i + 1 < end) {
            char *fname_dup = NULL;
            char *fname = toks[i + 1].text;
            if (es_tok_ends_with_dot(&toks[i + 1])) {
                fname_dup = strndup(toks[i + 1].text, strlen(toks[i + 1].text) - 1);
                fname = fname_dup;
            }
            int body_start = i + 2;
            if (body_start < end && (toks[body_start].type == ES_TOK_SEMI || es_tok_is_header_dot(&toks[body_start]))) {
                body_start++;
            }
            int depth = 1, end_pos = end;
            for (int k = body_start; k < end; k++) {
                if (toks[k].type == ES_TOK_WORD) {
                    if (is_kw(toks[k].text, "if") || is_kw(toks[k].text, "for") ||
                        is_kw(toks[k].text, "while") || is_kw(toks[k].text, "loop") || is_kw(toks[k].text, "fn") ||
                        is_kw(toks[k].text, "function")) {
                        depth++;
                    } else if (is_kw(toks[k].text, "end")) {
                        depth--;
                        if (depth == 0) {
                            end_pos = k;
                            break;
                        }
                    }
                }
            }
            char *body = join_toks(toks, body_start, end_pos);
            es_set_func(fname, body);
            free(fname_dup);
            free(body);
            status = ES_EXIT_OK;
            g_es.last_status = status;
            i = end_pos < end ? end_pos + 1 : end;
            continue;
        }

        int seg_start = i;
        while (i < end && toks[i].type != ES_TOK_SEMI && toks[i].type != ES_TOK_AND &&
               toks[i].type != ES_TOK_OR && toks[i].type != ES_TOK_BG) {
            i++;
        }
        int seg_end = i;
        int op = i < end ? toks[i].type : ES_TOK_SEMI;
        int bg = (op == ES_TOK_BG);
        int should_run = 1;
        if (last_op == ES_TOK_AND && status != 0) should_run = 0;
        else if (last_op == ES_TOK_OR && status == 0) should_run = 0;
        if (should_run && seg_start < seg_end) {
            status = exec_pipeline(toks, seg_start, seg_end, bg, raw_line);
            g_es.last_status = status;
        }
        last_op = op;
        if (i < end) {
            i++;
        }
    }
    return status;
}

static int bi_check(int argc, char **argv) {
    if (argc >= 2) {
        for (int i = 1; i < argc; i++) {
            if (i > 1) {
                fputc(' ', stderr);
            }
            fputs(argv[i], stderr);
        }
        fflush(stderr);
    }
    char buf[ES_MAX_LINE];
    if (!fgets(buf, sizeof(buf), stdin)) {
        return ES_EXIT_FAIL;
    }
    size_t l = strlen(buf);
    while (l > 0 && (buf[l - 1] == '\n' || buf[l - 1] == '\r')) {
        buf[--l] = '\0';
    }
    es_set_var("REPLY", buf, 0);
    if (!isatty(STDOUT_FILENO)) {
        printf("%s\n", buf);
        fflush(stdout);
    }
    return ES_EXIT_OK;
}

static char *es_rewrite_check_call(const char *line) {
    const char *s = line;
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    if (strncmp(s, "check(", 6) != 0) {
        return NULL;
    }
    const char *p = s + 6;
    int in_sq = 0;
    int in_dq = 0;
    int depth = 1;
    while (*p && depth > 0) {
        char c = *p;
        if (c == '\\' && !in_sq && p[1]) {
            p += 2;
            continue;
        }
        if (c == '\'' && !in_dq) {
            in_sq = !in_sq;
        } else if (c == '"' && !in_sq) {
            in_dq = !in_dq;
        } else if (!in_sq && !in_dq) {
            if (c == '(') depth++;
            else if (c == ')') depth--;
        }
        if (depth > 0) p++;
    }
    if (depth != 0) {
        return NULL;
    }
    size_t lead = (size_t)(s - line);
    size_t arg_len = (size_t)(p - (s + 6));
    size_t tail_len = strlen(p + 1);
    char *out = malloc(lead + 6 + arg_len + tail_len + 2);
    if (!out) {
        return NULL;
    }
    memcpy(out, line, lead);
    memcpy(out + lead, "check ", 6);
    memcpy(out + lead + 6, s + 6, arg_len);
    memcpy(out + lead + 6 + arg_len, p + 1, tail_len + 1);
    return out;
}

typedef struct {
    const char *s;
    const char *p;
} es_arith_ctx;

static void es_arith_skip_ws(es_arith_ctx *c) {
    while (*c->p == ' ' || *c->p == '\t' || *c->p == '\n' || *c->p == '\r') {
        c->p++;
    }
}

static long long es_arith_get_var(const char *name) {
    char *v = es_get_var(name);
    if (!v || !v[0]) {
        return 0;
    }
    char *ep = NULL;
    long long val = strtoll(v, &ep, 0);
    return ep && ep != v ? val : 0;
}

static void es_arith_set_var(const char *name, long long val) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%lld", val);
    es_set_var(name, buf, 0);
}

static int es_arith_read_ident(es_arith_ctx *c, char *out, size_t out_sz) {
    es_arith_skip_ws(c);
    const char *st = c->p;
    if (*st == '$') {
        st++;
    }
    if (!isalpha((unsigned char)*st) && *st != '_') {
        return 0;
    }
    size_t len = 0;
    while (isalnum((unsigned char)st[len]) || st[len] == '_') {
        if (len + 1 < out_sz) {
            out[len] = st[len];
        }
        len++;
    }
    if (out_sz > 0) {
        out[len < out_sz ? len : out_sz - 1] = '\0';
    }
    c->p = st + len;
    return 1;
}

static long long es_arith_comma(es_arith_ctx *c);

static long long es_arith_primary(es_arith_ctx *c) {
    es_arith_skip_ws(c);
    if (*c->p == '(') {
        c->p++;
        long long v = es_arith_comma(c);
        es_arith_skip_ws(c);
        if (*c->p == ')') {
            c->p++;
        }
        return v;
    }
    if (isdigit((unsigned char)*c->p)) {
        char *ep = NULL;
        long long v = strtoll(c->p, &ep, 0);
        if (ep && ep > c->p) {
            c->p = ep;
        }
        return v;
    }
    char name[ES_MAX_NAME];
    const char *save = c->p;
    if (es_arith_read_ident(c, name, sizeof(name))) {
        es_arith_skip_ws(c);
        if (c->p[0] == '+' && c->p[1] == '+') {
            c->p += 2;
            long long v = es_arith_get_var(name);
            es_arith_set_var(name, v + 1);
            return v;
        }
        if (c->p[0] == '-' && c->p[1] == '-') {
            c->p += 2;
            long long v = es_arith_get_var(name);
            es_arith_set_var(name, v - 1);
            return v;
        }
        return es_arith_get_var(name);
    }
    c->p = save;
    return 0;
}

static long long es_arith_unary(es_arith_ctx *c) {
    es_arith_skip_ws(c);
    if (c->p[0] == '+' && c->p[1] == '+') {
        c->p += 2;
        char name[ES_MAX_NAME];
        if (es_arith_read_ident(c, name, sizeof(name))) {
            long long v = es_arith_get_var(name) + 1;
            es_arith_set_var(name, v);
            return v;
        }
        return 0;
    }
    if (c->p[0] == '-' && c->p[1] == '-') {
        c->p += 2;
        char name[ES_MAX_NAME];
        if (es_arith_read_ident(c, name, sizeof(name))) {
            long long v = es_arith_get_var(name) - 1;
            es_arith_set_var(name, v);
            return v;
        }
        return 0;
    }
    if (*c->p == '+') {
        c->p++;
        return es_arith_unary(c);
    }
    if (*c->p == '-') {
        c->p++;
        return -es_arith_unary(c);
    }
    if (*c->p == '!') {
        c->p++;
        return !es_arith_unary(c);
    }
    if (*c->p == '~') {
        c->p++;
        return ~es_arith_unary(c);
    }
    return es_arith_primary(c);
}

static long long es_arith_mul(es_arith_ctx *c) {
    long long v = es_arith_unary(c);
    while (1) {
        es_arith_skip_ws(c);
        char op = *c->p;
        if (op == '*' || op == '/' || op == '%') {
            c->p++;
            long long r = es_arith_unary(c);
            if (op == '*') v *= r;
            else if (op == '/') v = (r != 0) ? (v / r) : 0;
            else v = (r != 0) ? (v % r) : 0;
        } else {
            break;
        }
    }
    return v;
}

static long long es_arith_add(es_arith_ctx *c) {
    long long v = es_arith_mul(c);
    while (1) {
        es_arith_skip_ws(c);
        char op = *c->p;
        if ((op == '+' || op == '-') && c->p[1] != op && c->p[1] != '=') {
            c->p++;
            long long r = es_arith_mul(c);
            v = (op == '+') ? (v + r) : (v - r);
        } else {
            break;
        }
    }
    return v;
}

static long long es_arith_rel(es_arith_ctx *c) {
    long long v = es_arith_add(c);
    while (1) {
        es_arith_skip_ws(c);
        if (c->p[0] == '<' && c->p[1] == '=') {
            c->p += 2;
            v = (v <= es_arith_add(c));
        } else if (c->p[0] == '>' && c->p[1] == '=') {
            c->p += 2;
            v = (v >= es_arith_add(c));
        } else if (c->p[0] == '<') {
            c->p++;
            v = (v < es_arith_add(c));
        } else if (c->p[0] == '>') {
            c->p++;
            v = (v > es_arith_add(c));
        } else {
            break;
        }
    }
    return v;
}

static long long es_arith_eq(es_arith_ctx *c) {
    long long v = es_arith_rel(c);
    while (1) {
        es_arith_skip_ws(c);
        if (c->p[0] == '=' && c->p[1] == '=') {
            c->p += 2;
            v = (v == es_arith_rel(c));
        } else if (c->p[0] == '!' && c->p[1] == '=') {
            c->p += 2;
            v = (v != es_arith_rel(c));
        } else {
            break;
        }
    }
    return v;
}

static long long es_arith_and(es_arith_ctx *c) {
    long long v = es_arith_eq(c);
    while (1) {
        es_arith_skip_ws(c);
        if (c->p[0] == '&' && c->p[1] == '&') {
            c->p += 2;
            long long r = es_arith_eq(c);
            v = (v && r);
        } else {
            break;
        }
    }
    return v;
}

static long long es_arith_or(es_arith_ctx *c) {
    long long v = es_arith_and(c);
    while (1) {
        es_arith_skip_ws(c);
        if (c->p[0] == '|' && c->p[1] == '|') {
            c->p += 2;
            long long r = es_arith_and(c);
            v = (v || r);
        } else {
            break;
        }
    }
    return v;
}

static long long es_arith_assign(es_arith_ctx *c) {
    es_arith_skip_ws(c);
    if (strncmp(c->p, "int", 3) == 0 && (c->p[3] == ' ' || c->p[3] == '\t')) {
        c->p += 3;
        es_arith_skip_ws(c);
    }
    const char *save = c->p;
    char name[ES_MAX_NAME];
    if (es_arith_read_ident(c, name, sizeof(name))) {
        es_arith_skip_ws(c);
        int op = 0;
        if (c->p[0] == '=' && c->p[1] != '=') { op = '='; c->p++; }
        else if (c->p[0] == '+' && c->p[1] == '=') { op = '+'; c->p += 2; }
        else if (c->p[0] == '-' && c->p[1] == '=') { op = '-'; c->p += 2; }
        else if (c->p[0] == '*' && c->p[1] == '=') { op = '*'; c->p += 2; }
        else if (c->p[0] == '/' && c->p[1] == '=') { op = '/'; c->p += 2; }
        else if (c->p[0] == '%' && c->p[1] == '=') { op = '%'; c->p += 2; }
        if (op) {
            long long r = es_arith_assign(c);
            long long cur = es_arith_get_var(name);
            long long nv = r;
            if (op == '+') nv = cur + r;
            else if (op == '-') nv = cur - r;
            else if (op == '*') nv = cur * r;
            else if (op == '/') nv = (r != 0) ? (cur / r) : 0;
            else if (op == '%') nv = (r != 0) ? (cur % r) : 0;
            es_arith_set_var(name, nv);
            return nv;
        }
        c->p = save;
    }
    return es_arith_or(c);
}

static long long es_arith_comma(es_arith_ctx *c) {
    long long v = es_arith_assign(c);
    while (1) {
        es_arith_skip_ws(c);
        if (*c->p == ',') {
            c->p++;
            v = es_arith_assign(c);
        } else {
            break;
        }
    }
    return v;
}

static long long es_arith_eval(const char *expr) {
    if (!expr) {
        return 0;
    }
    es_arith_ctx ctx = { expr, expr };
    es_arith_skip_ws(&ctx);
    if (!*ctx.p) {
        return 0;
    }
    return es_arith_comma(&ctx);
}

static const char *es_c_for_match_close_block(const char *start) {
    const char *p = start;
    int depth = 1;
    int in_sq = 0;
    int in_dq = 0;
    while (*p) {
        char ch = *p;
        if (in_sq) {
            if (ch == '\'') in_sq = 0;
            p++;
            continue;
        }
        if (in_dq) {
            if (ch == '\\' && p[1]) { p += 2; continue; }
            if (ch == '"') in_dq = 0;
            p++;
            continue;
        }
        if (ch == '\'') { in_sq = 1; p++; continue; }
        if (ch == '"') { in_dq = 1; p++; continue; }
        if (ch == '\\' && p[1]) { p += 2; continue; }
        if (ch == '{') {
            depth++;
            p++;
            continue;
        }
        if (ch == '}') {
            depth--;
            if (depth == 0) {
                return p;
            }
            p++;
            continue;
        }
        p++;
    }
    return NULL;
}

static int es_c_for_match_word(const char *p, const char *kw) {
    size_t kl = strlen(kw);
    if (strncmp(p, kw, kl) != 0) {
        return 0;
    }
    char after = p[kl];
    return after == '\0' || isspace((unsigned char)after) || after == ';' || after == '(' || after == ')' || after == '{' || after == '}';
}

static const char *es_c_for_find_end_kw(const char *start, size_t *out_kw_len) {
    const char *p = start;
    int depth = 1;
    int in_sq = 0;
    int in_dq = 0;
    int at_cmd = 1;
    while (*p) {
        char ch = *p;
        if (in_sq) {
            if (ch == '\'') in_sq = 0;
            p++;
            continue;
        }
        if (in_dq) {
            if (ch == '\\' && p[1]) { p += 2; continue; }
            if (ch == '"') in_dq = 0;
            p++;
            continue;
        }
        if (ch == '\'') { in_sq = 1; at_cmd = 0; p++; continue; }
        if (ch == '"') { in_dq = 1; at_cmd = 0; p++; continue; }
        if (ch == '\\' && p[1]) { at_cmd = 0; p += 2; continue; }
        if (ch == ';') { at_cmd = 1; p++; continue; }
        if (isspace((unsigned char)ch)) { p++; continue; }
        if (at_cmd) {
            if (es_c_for_match_word(p, "if") || es_c_for_match_word(p, "for") ||
                es_c_for_match_word(p, "while") || es_c_for_match_word(p, "loop") || es_c_for_match_word(p, "fn") ||
                es_c_for_match_word(p, "function")) {
                if (es_c_for_match_word(p, "for")) {
                    const char *q = p + 3;
                    while (*q == ' ' || *q == '\t') q++;
                    if (*q == '(') {
                        int pd = 0;
                        while (*q) {
                            if (*q == '(') pd++;
                            else if (*q == ')') { pd--; if (pd == 0) { q++; break; } }
                            q++;
                        }
                        while (*q == ' ' || *q == '\t') q++;
                        if (*q == '{') {
                            const char *cb = es_c_for_match_close_block(q + 1);
                            if (cb) { p = cb + 1; at_cmd = 0; continue; }
                        }
                    }
                }
                depth++;
            } else if (es_c_for_match_word(p, "end") || es_c_for_match_word(p, "fi") || es_c_for_match_word(p, "done")) {
                size_t kl = es_c_for_match_word(p, "done") ? 4 : (es_c_for_match_word(p, "end") ? 3 : 2);
                if (depth == 1 && (kl == 3 || kl == 4)) {
                    if (out_kw_len) *out_kw_len = kl;
                    return p;
                }
                depth--;
                if (depth == 0) {
                    if (out_kw_len) *out_kw_len = kl;
                    return p;
                }
            }
            at_cmd = 0;
        }
        p++;
    }
    return NULL;
}

static int es_try_exec_c_for(const char *line, int *out_status) {
    const char *p = line;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (strncmp(p, "for", 3) != 0) {
        return 0;
    }
    if (p[3] != ' ' && p[3] != '\t' && p[3] != '(') {
        return 0;
    }
    p += 3;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    const char *hdr_start = NULL;
    const char *hdr_end = NULL;
    const char *after_paren = NULL;
    if (*p == '(') {
        int dbl_paren = (p[1] == '(');
        hdr_start = p + (dbl_paren ? 2 : 1);
        const char *q = p;
        int pd = 0;
        int in_sq = 0;
        int in_dq = 0;
        while (*q) {
            char ch = *q;
            if (in_sq) {
                if (ch == '\'') in_sq = 0;
                q++;
                continue;
            }
            if (in_dq) {
                if (ch == '\\' && q[1]) { q += 2; continue; }
                if (ch == '"') in_dq = 0;
                q++;
                continue;
            }
            if (ch == '\'') { in_sq = 1; q++; continue; }
            if (ch == '"') { in_dq = 1; q++; continue; }
            if (ch == '\\' && q[1]) { q += 2; continue; }
            if (ch == '(') pd++;
            else if (ch == ')') {
                pd--;
                if (pd == 0) {
                    if (dbl_paren) {
                        if (q > hdr_start && q[-1] == ')') {
                            hdr_end = q - 1;
                            after_paren = q + 1;
                        }
                    } else {
                        hdr_end = q;
                        after_paren = q + 1;
                    }
                    break;
                }
            }
            q++;
        }
    } else {
        const char *tw = p;
        while (*tw && !isspace((unsigned char)*tw) && *tw != ';' && *tw != ',' && *tw != '=') {
            tw++;
        }
        if (*tw == ' ' || *tw == '\t') {
            const char *nw = tw;
            while (*nw == ' ' || *nw == '\t') nw++;
            if (es_c_for_match_word(nw, "in")) {
                return 0;
            }
        }
        hdr_start = p;
        const char *q = p;
        int pd = 0;
        int in_sq = 0;
        int in_dq = 0;
        while (*q) {
            char ch = *q;
            if (in_sq) {
                if (ch == '\'') in_sq = 0;
                q++;
                continue;
            }
            if (in_dq) {
                if (ch == '\\' && q[1]) { q += 2; continue; }
                if (ch == '"') in_dq = 0;
                q++;
                continue;
            }
            if (ch == '\'') { in_sq = 1; q++; continue; }
            if (ch == '"') { in_dq = 1; q++; continue; }
            if (ch == '\\' && q[1]) { q += 2; continue; }
            if (ch == '(') { pd++; q++; continue; }
            if (ch == ')' && pd > 0) { pd--; q++; continue; }
            if (ch == '.' && pd == 0) {
                char nxt = q[1];
                int prev_dot = (q > hdr_start && q[-1] == '.');
                if (!prev_dot && (nxt == '\0' || nxt == ' ' || nxt == '\t' || nxt == '{' || nxt == ';')) {
                    hdr_end = q;
                    after_paren = q + 1;
                    break;
                }
            }
            q++;
        }
    }
    if (!hdr_start || !hdr_end || !after_paren) {
        return 0;
    }
    const char *semi1 = NULL;
    const char *semi2 = NULL;
    int semi_cnt = 0;
    int sub_pd = 0;
    for (const char *s = hdr_start; s < hdr_end; s++) {
        if (*s == '(') sub_pd++;
        else if (*s == ')') sub_pd--;
        else if (*s == ';' && sub_pd == 0) {
            if (!semi1) semi1 = s;
            else if (!semi2) semi2 = s;
            semi_cnt++;
        }
    }
    if (semi_cnt == 0) {
        semi1 = NULL;
        semi2 = NULL;
        int comma_cnt = 0;
        sub_pd = 0;
        for (const char *s = hdr_start; s < hdr_end; s++) {
            if (*s == '(') sub_pd++;
            else if (*s == ')') sub_pd--;
            else if (*s == ',' && sub_pd == 0) {
                if (!semi1) semi1 = s;
                else if (!semi2) semi2 = s;
                comma_cnt++;
            }
        }
        if (comma_cnt != 2) {
            return 0;
        }
    } else if (semi_cnt != 2) {
        return 0;
    }
    char *init_expr = strndup(hdr_start, (size_t)(semi1 - hdr_start));
    char *cond_expr = strndup(semi1 + 1, (size_t)(semi2 - (semi1 + 1)));
    char *step_expr = strndup(semi2 + 1, (size_t)(hdr_end - (semi2 + 1)));

    const char *bp = after_paren;
    while (*bp == ' ' || *bp == '\t') {
        bp++;
    }
    char *body = NULL;
    const char *trailing = NULL;
    if (*bp == '{') {
        const char *cb = es_c_for_match_close_block(bp + 1);
        if (!cb) {
            fprintf(stderr, "%s: for: missing closing '}'\n", ES_NAME);
            free(init_expr);
            free(cond_expr);
            free(step_expr);
            *out_status = ES_EXIT_FAIL;
            return 1;
        }
        body = strndup(bp + 1, (size_t)(cb - (bp + 1)));
        trailing = cb + 1;
    } else {
        int had_sep = 0;
        if (*bp == ';') {
            had_sep = 1;
            bp++;
            while (*bp == ' ' || *bp == '\t') bp++;
        }
        if (es_c_for_match_word(bp, "do")) {
            had_sep = 1;
            bp += 2;
            while (*bp == ' ' || *bp == '\t' || *bp == ';') bp++;
        }
        size_t kw_len = 0;
        const char *end_kw = es_c_for_find_end_kw(bp, &kw_len);
        if (end_kw) {
            body = strndup(bp, (size_t)(end_kw - bp));
            trailing = end_kw + kw_len;
        } else if (!had_sep && *bp) {
            body = strdup(bp);
            trailing = bp + strlen(bp);
        } else {
            body = strdup(bp);
            trailing = bp + strlen(bp);
        }
    }

    int status = ES_EXIT_OK;
    es_arith_eval(init_expr);
    int has_cond = 0;
    for (const char *cs = cond_expr; *cs; cs++) {
        if (!isspace((unsigned char)*cs)) {
            has_cond = 1;
            break;
        }
    }
    while (!g_es.should_exit) {
        if (has_cond && !es_arith_eval(cond_expr)) {
            break;
        }
        if (body && *body) {
            status = es_exec_line(body);
            g_es.last_status = status;
        }
        if (g_es.should_exit) {
            break;
        }
        es_arith_eval(step_expr);
    }

    free(init_expr);
    free(cond_expr);
    free(step_expr);
    free(body);

    if (trailing) {
        while (*trailing == ' ' || *trailing == '\t' || *trailing == ';') {
            trailing++;
        }
        if (*trailing && !g_es.should_exit) {
            status = es_exec_line(trailing);
        }
    }
    g_es.last_status = status;
    *out_status = status;
    return 1;
}

static int es_try_exec_posix_func(const char *line, int *out_status) {
    const char *p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (!(isalpha((unsigned char)*p) || *p == '_')) return 0;
    const char *ns = p;
    while (isalnum((unsigned char)*p) || *p == '_') p++;
    size_t nlen = (size_t)(p - ns);
    if (nlen == 0) return 0;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '(') return 0;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != ')') return 0;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '{') return 0;
    const char *bclose = es_c_for_match_close_block(p + 1);
    if (!bclose) return 0;
    const char *tail = bclose + 1;
    while (*tail == ' ' || *tail == '\t' || *tail == ';') tail++;
    if (*tail != '\0') return 0;
    char *fname = strndup(ns, nlen);
    char *body = strndup(p + 1, (size_t)(bclose - (p + 1)));
    if (fname && body) {
        es_set_func(fname, body);
    }
    free(fname);
    free(body);
    g_es.last_status = ES_EXIT_OK;
    *out_status = ES_EXIT_OK;
    return 1;
}

static int es_bash_is_ident_start(char c) {
    return isalpha((unsigned char)c) || c == '_';
}

static int es_bash_is_ident_char(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

static int es_bash_word_eq(const char *p, const char *kw) {
    size_t kl = strlen(kw);
    if (strncmp(p, kw, kl) != 0) return 0;
    char nxt = p[kl];
    return nxt == '\0' || isspace((unsigned char)nxt) || nxt == ';';
}

static int es_needs_bash_fallback(const char *line) {
    if (!line || !*line || g_es.tracking_config) {
        return 0;
    }
    const char *s = line;
    while (*s == ' ' || *s == '\t') s++;
    if (*s == '\0' || *s == '#') return 0;
    if (es_bash_word_eq(s, "declare") || es_bash_word_eq(s, "typeset") ||
        es_bash_word_eq(s, "local") || es_bash_word_eq(s, "readonly") ||
        es_bash_word_eq(s, "shopt") || es_bash_word_eq(s, "mapfile") ||
        es_bash_word_eq(s, "readarray") || es_bash_word_eq(s, "coproc") ||
        es_bash_word_eq(s, "select") || es_bash_word_eq(s, "trap") ||
        es_bash_word_eq(s, "[[")) {
        return 1;
    }
    int in_sq = 0, in_dq = 0;
    for (const char *p = s; *p; p++) {
        char c = *p;
        if (in_sq) {
            if (c == '\'') in_sq = 0;
            continue;
        }
        if (c == '\\' && p[1]) {
            p++;
            continue;
        }
        if (in_dq) {
            if (c == '"') { in_dq = 0; continue; }
            if (c == '$' && p[1] == '{') {
                const char *q = p + 2;
                if (*q == '!' && es_bash_is_ident_start(q[1])) return 1;
                while (es_bash_is_ident_char(*q)) q++;
                if (q > p + 2 && (*q == '[' || *q == '/' || *q == ':' || *q == '^' || *q == ',')) {
                    if (*q == ':' && (q[1] == '-' || q[1] == '=' || q[1] == '+' || q[1] == '?')) {
                    } else {
                        return 1;
                    }
                }
            }
            continue;
        }
        if (c == '\'') { in_sq = 1; continue; }
        if (c == '"') { in_dq = 1; continue; }
        if (c == '$' && p[1] == '\'') {
            p += 2;
            while (*p && *p != '\'') {
                if (*p == '\\' && p[1]) p += 2;
                else p++;
            }
            if (!*p) break;
            continue;
        }
        if (c == '$' && p[1] == '{') {
            const char *q = p + 2;
            if (*q == '!' && es_bash_is_ident_start(q[1])) return 1;
            while (es_bash_is_ident_char(*q)) q++;
            if (q > p + 2 && (*q == '[' || *q == '/' || *q == ':' || *q == '^' || *q == ',')) {
                if (*q == ':' && (q[1] == '-' || q[1] == '=' || q[1] == '+' || q[1] == '?')) {
                } else {
                    return 1;
                }
            }
        }
        if (c == '<' && p[1] == '<') return 1;
        if ((c == '<' || c == '>') && p[1] == '(') return 1;
        if (c == '&' && p[1] == '>') return 1;
        if (c == '[' && p[1] == '[' && (p == s || isspace((unsigned char)p[-1]) || p[-1] == ';' || p[-1] == '&' || p[-1] == '|')) return 1;
        if (c == '=' && p[1] == '(' && p > s && es_bash_is_ident_char(p[-1])) return 1;
        if (c == '+' && p[1] == '=' && p[2] == '(' && p > s && es_bash_is_ident_char(p[-1])) return 1;
        if (c == ';' && p[1] != ';') {
            const char *n = p + 1;
            while (*n == ' ' || *n == '\t') n++;
            if (es_bash_word_eq(n, "[[") || es_bash_word_eq(n, "declare") ||
                es_bash_word_eq(n, "local") || es_bash_word_eq(n, "shopt") ||
                es_bash_word_eq(n, "mapfile") || es_bash_word_eq(n, "readarray")) {
                return 1;
            }
        }
    }
    return 0;
}

static int es_exec_via_bash(const char *cmd, const char *script_path) {
    pid_t pid = fork();
    if (pid < 0) {
        fprintf(stderr, "%s: fork: %s\n", ES_NAME, strerror(errno));
        g_es.last_status = ES_EXIT_FAIL;
        return ES_EXIT_FAIL;
    }
    if (pid == 0) {
        signal(SIGINT, SIG_DFL);
        signal(SIGQUIT, SIG_DFL);
        signal(SIGTSTP, SIG_DFL);
        signal(SIGTTIN, SIG_DFL);
        signal(SIGTTOU, SIG_DFL);
        for (int i = 0; i < g_es.var_count; i++) {
            const char *k = g_es.vars[i].name;
            const char *v = g_es.vars[i].value;
            if (!k || !v || !es_bash_is_ident_start(k[0])) continue;
            if (strcmp(k, "PWD") == 0 || strcmp(k, "OLDPWD") == 0) continue;
            int valid = 1;
            for (const char *kp = k + 1; *kp; kp++) {
                if (!es_bash_is_ident_char(*kp)) { valid = 0; break; }
            }
            if (valid) setenv(k, v, 1);
        }
        if (script_path) {
            char *argv[] = { "bash", (char *)script_path, NULL };
            execvp("bash", argv);
        } else {
            char *argv[] = { "bash", "-c", (char *)cmd, NULL };
            execvp("bash", argv);
        }
        fprintf(stderr, "%s: bash: %s\n", ES_NAME, strerror(errno));
        _exit(127);
    }
    int st = 0;
    while (waitpid(pid, &st, 0) < 0) {
        if (errno != EINTR) {
            g_es.last_status = ES_EXIT_FAIL;
            return ES_EXIT_FAIL;
        }
    }
    int rc = ES_EXIT_FAIL;
    if (WIFEXITED(st)) rc = WEXITSTATUS(st);
    else if (WIFSIGNALED(st)) rc = 128 + WTERMSIG(st);
    g_es.last_status = rc;
    return rc;
}

static int es_exec_line(const char *line) {
    if (!line || !*line) {
        return g_es.last_status;
    }
    if (es_needs_bash_fallback(line)) {
        return es_exec_via_bash(line, NULL);
    }
    int pfunc_status = 0;
    if (es_try_exec_posix_func(line, &pfunc_status)) {
        return pfunc_status;
    }
    int cfor_status = 0;
    if (es_try_exec_c_for(line, &cfor_status)) {
        return cfor_status;
    }
    char *rewritten = es_rewrite_check_call(line);
    const char *src = rewritten ? rewritten : line;
    es_token toks[ES_MAX_TOKENS];
    int ntoks = tokenize(src, toks, ES_MAX_TOKENS);
    if (ntoks == 0) {
        free(rewritten);
        return g_es.last_status;
    }
    int status = exec_tokens_range(toks, 0, ntoks, src);
    free_tokens(toks, ntoks);
    free(rewritten);
    return status;
}

static int es_exec_script(const char *path) {
    FILE *fp = fopen(path, "r");
    if (!fp) {
        fprintf(stderr, "%s: %s: %s\n", ES_NAME, path, strerror(errno));
        return ES_EXIT_FAIL;
    }
    if (g_es.tracking_config) {
        struct stat wst;
        if (fstat(fileno(fp), &wst) == 0) {
            es_watch_file(path, &wst);
        }
    } else {
        char first_line[256];
        if (fgets(first_line, sizeof(first_line), fp)) {
            if (strncmp(first_line, "#!", 2) == 0 && strstr(first_line, "bash") != NULL) {
                fclose(fp);
                return es_exec_via_bash(NULL, path);
            }
        }
        rewind(fp);
    }
    char *saved_dir = g_es.script_dir;
    const char *slash = strrchr(path, '/');
    if (slash) {
        size_t dlen = (size_t)(slash - path);
        if (dlen == 0) {
            g_es.script_dir = strdup("/");
        } else {
            char *nd = malloc(dlen + 1);
            if (nd) {
                memcpy(nd, path, dlen);
                nd[dlen] = '\0';
            }
            g_es.script_dir = nd;
        }
    } else {
        g_es.script_dir = strdup(".");
    }
    size_t cap = ES_MAX_CMD;
    size_t len = 0;
    char *accum = malloc(cap);
    accum[0] = '\0';
    int block_depth = 0;
    int brace_depth = 0;
    int status = ES_EXIT_OK;
    char line[ES_MAX_LINE];

    while (fgets(line, sizeof(line), fp) && !g_es.should_exit) {
        size_t l = strlen(line);
        while (l > 0 && (line[l - 1] == '\n' || line[l - 1] == '\r')) {
            line[--l] = '\0';
        }
        char *p = line;
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (*p == '\0' || *p == '#') {
            continue;
        }
        char first[ES_MAX_NAME];
        size_t fi = 0;
        while (p[fi] && !isspace((unsigned char)p[fi]) && p[fi] != ';' && p[fi] != '(' && fi + 1 < sizeof(first)) {
            first[fi] = p[fi];
            fi++;
        }
        first[fi] = '\0';
        int is_cfor_brace = 0;
        if (strcmp(first, "for") == 0) {
            const char *fp2 = p + fi;
            while (*fp2 == ' ' || *fp2 == '\t') fp2++;
            if (*fp2 == '(') {
                int pd = 0;
                const char *q = fp2;
                while (*q) {
                    if (*q == '(') pd++;
                    else if (*q == ')') { pd--; if (pd == 0) { q++; break; } }
                    q++;
                }
                while (*q == ' ' || *q == '\t') q++;
                if (*q == '{') {
                    is_cfor_brace = 1;
                }
            } else {
                const char *q = fp2;
                int pd = 0;
                while (*q) {
                    if (*q == '(') pd++;
                    else if (*q == ')' && pd > 0) pd--;
                    else if (*q == '.' && pd == 0) {
                        char nxt = q[1];
                        if (q > fp2 && q[-1] != '.' && (nxt == '\0' || nxt == ' ' || nxt == '\t' || nxt == '{')) {
                            q++;
                            while (*q == ' ' || *q == '\t') q++;
                            if (*q == '{') {
                                is_cfor_brace = 1;
                            }
                            break;
                        }
                    }
                    q++;
                }
            }
        }
        int is_pfunc_brace = 0;
        if (brace_depth == 0 && block_depth == 0) {
            const char *fp2 = p;
            if (isalpha((unsigned char)*fp2) || *fp2 == '_') {
                while (isalnum((unsigned char)*fp2) || *fp2 == '_') fp2++;
                while (*fp2 == ' ' || *fp2 == '\t') fp2++;
                if (*fp2 == '(') {
                    fp2++;
                    while (*fp2 == ' ' || *fp2 == '\t') fp2++;
                    if (*fp2 == ')') {
                        fp2++;
                        while (*fp2 == ' ' || *fp2 == '\t') fp2++;
                        if (*fp2 == '{') is_pfunc_brace = 1;
                    }
                }
            }
        }
        int same_line_close = 0;
        if (!is_cfor_brace && !is_pfunc_brace &&
            (strcmp(first, "if") == 0 || strcmp(first, "for") == 0 ||
             strcmp(first, "while") == 0 || strcmp(first, "until") == 0 || strcmp(first, "loop") == 0 ||
             strcmp(first, "case") == 0 || strcmp(first, "fn") == 0 ||
             strcmp(first, "function") == 0)) {
            if (strcmp(first, "case") == 0 && strstr(p, "esac") != NULL) same_line_close = 1;
            else if (strcmp(first, "if") == 0 && strstr(p, "; fi") != NULL) same_line_close = 1;
            else if ((strcmp(first, "for") == 0 || strcmp(first, "while") == 0 || strcmp(first, "until") == 0 || strcmp(first, "loop") == 0) && (strstr(p, "done") != NULL || (strcmp(first, "loop") == 0 && strstr(p, "; end") != NULL))) same_line_close = 1;
            if (!same_line_close) block_depth++;
        }
        if (is_cfor_brace || is_pfunc_brace || brace_depth > 0) {
            int in_sq = 0;
            int in_dq = 0;
            for (const char *bp = p; *bp; bp++) {
                if (in_sq) { if (*bp == '\'') in_sq = 0; continue; }
                if (in_dq) { if (*bp == '\\' && bp[1]) { bp++; continue; } if (*bp == '"') in_dq = 0; continue; }
                if (*bp == '\'') { in_sq = 1; continue; }
                if (*bp == '"') { in_dq = 1; continue; }
                if (*bp == '{') brace_depth++;
                else if (*bp == '}' && brace_depth > 0) brace_depth--;
            }
        }
        if (len > 0) {
            buf_append_str(&accum, &cap, &len, " ; ");
        }
        buf_append_str(&accum, &cap, &len, p);
        if (block_depth > 0 && (strcmp(first, "end") == 0 || strcmp(first, "fi") == 0 || strcmp(first, "done") == 0 || strcmp(first, "esac") == 0)) {
            block_depth--;
        }
        if (block_depth == 0 && brace_depth == 0) {
            status = es_exec_line(accum);
            len = 0;
            accum[0] = '\0';
        }
    }
    if (len > 0 && !g_es.should_exit) {
        status = es_exec_line(accum);
    }
    free(accum);
    fclose(fp);
    free(g_es.script_dir);
    g_es.script_dir = saved_dir;
    return status;
}

static int es_is_builtin(const char *cmd) {
    if (!cmd) {
        return 0;
    }
    for (int i = 0; k_builtins[i]; i++) {
        if (strcmp(cmd, k_builtins[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

static char *join_args(int argc, char **argv, int start) {
    size_t total = 0;
    for (int i = start; i < argc; i++) {
        total += strlen(argv[i]) + 1;
    }
    char *out = malloc(total + 1);
    out[0] = '\0';
    for (int i = start; i < argc; i++) {
        if (i > start) {
            strcat(out, " ");
        }
        strcat(out, argv[i]);
    }
    return out;
}

static int cd_to(const char *target) {
    char oldpwd[ES_MAX_PATH];
    if (!getcwd(oldpwd, sizeof(oldpwd))) {
        oldpwd[0] = '\0';
    }
    if (chdir(target) != 0) {
        return -1;
    }
    if (oldpwd[0]) {
        setenv("OLDPWD", oldpwd, 1);
    }
    char newpwd[ES_MAX_PATH];
    if (getcwd(newpwd, sizeof(newpwd))) {
        setenv("PWD", newpwd, 1);
        es_record_dir(newpwd);
    }
    return 0;
}

static void es_maybe_auto_ls(void) {
    if (!g_es.auto_ls_enabled || !g_es.interactive || g_es.reloading_config || !isatty(STDOUT_FILENO)) {
        return;
    }
    char *ls_argv[] = { "ls", NULL };
    es_run_ls(1, ls_argv);
}

static int bi_cd(int argc, char **argv) {
    const char *target = NULL;
    if (argc < 2 || strcmp(argv[1], "~") == 0) {
        target = getenv("HOME");
    } else if (strcmp(argv[1], "-") == 0) {
        target = getenv("OLDPWD");
        if (target) {
            printf("%s\n", target);
        }
    } else {
        target = argv[1];
    }
    if (!target || !*target) {
        fprintf(stderr, "cd: HOME not set\n");
        return ES_EXIT_FAIL;
    }
    if (cd_to(target) == 0) {
        es_maybe_auto_ls();
        return ES_EXIT_OK;
    }
    if (argc >= 2 && strcmp(argv[1], "-") != 0 && strcmp(argv[1], "~") != 0) {
        const char *jump = es_find_dir(argv[1]);
        if (jump && cd_to(jump) == 0) {
            es_maybe_auto_ls();
            return ES_EXIT_OK;
        }
    }
    fprintf(stderr, "cd: %s: %s\n", target, strerror(errno));
    return ES_EXIT_FAIL;
}

static int bi_z(int argc, char **argv) {
    if (argc < 2) {
        for (int i = 0; i < g_es.dir_count; i++) {
            printf("%4d  %s\n", g_es.dirs[i].score, g_es.dirs[i].path);
        }
        return ES_EXIT_OK;
    }
    const char *jump = es_find_dir(argv[1]);
    if (!jump) {
        if (cd_to(argv[1]) == 0) {
            es_maybe_auto_ls();
            return ES_EXIT_OK;
        }
        fprintf(stderr, "z: no match for '%s'\n", argv[1]);
        return ES_EXIT_FAIL;
    }
    if (cd_to(jump) != 0) {
        fprintf(stderr, "z: %s: %s\n", jump, strerror(errno));
        return ES_EXIT_FAIL;
    }
    es_maybe_auto_ls();
    return ES_EXIT_OK;
}

typedef struct {
    char *name;
    struct stat lst;
    int is_dir;
    int is_link;
    int is_exec;
} es_ls_item;

static int cmp_ls(const void *a, const void *b) {
    const es_ls_item *x = (const es_ls_item *)a;
    const es_ls_item *y = (const es_ls_item *)b;
    if (x->is_dir != y->is_dir) {
        return y->is_dir - x->is_dir;
    }
    return strcasecmp(x->name, y->name);
}

static const char *lsd_icon(const es_ls_item *it) {
    mode_t m = it->lst.st_mode;
    if (S_ISLNK(m)) {
        struct stat st;
        if (stat(it->name, &st) == 0 && S_ISDIR(st.st_mode)) {
            return ES_ICO_LINK_DIR;
        }
        return ES_ICO_LINK_FILE;
    }
    if (S_ISSOCK(m)) return ES_ICO_SOCK;
    if (S_ISFIFO(m)) return ES_ICO_PIPE;
    if (S_ISCHR(m)) return ES_ICO_DEV_CHAR;
    if (S_ISBLK(m)) return ES_ICO_DEV_BLOCK;

    for (int i = 0; k_lsd_names[i].key; i++) {
        if (strcasecmp(it->name, k_lsd_names[i].key) == 0) {
            return k_lsd_names[i].icon;
        }
    }
    const char *dot = strrchr(it->name, '.');
    if (dot && dot[1] != '\0' && dot != it->name) {
        for (int i = 0; k_lsd_exts[i].key; i++) {
            if (strcasecmp(dot + 1, k_lsd_exts[i].key) == 0) {
                return k_lsd_exts[i].icon;
            }
        }
    }
    if (it->is_dir) return ES_ICO_DIR;
    if (it->is_exec) return ES_ICO_EXEC;
    return ES_ICO_FILE;
}

static const char *ls_color(const es_ls_item *it) {
    if (it->is_link) return ES_COL_CYAN;
    if (it->is_dir) return ES_COL_BLUE;
    if (it->is_exec) return ES_COL_GREEN;
    return ES_COL_RESET;
}

static void fmt_mode(mode_t m, char *out) {
    out[0] = S_ISDIR(m) ? 'd' : (S_ISLNK(m) ? 'l' : '-');
    out[1] = (m & S_IRUSR) ? 'r' : '-';
    out[2] = (m & S_IWUSR) ? 'w' : '-';
    out[3] = (m & S_IXUSR) ? 'x' : '-';
    out[4] = (m & S_IRGRP) ? 'r' : '-';
    out[5] = (m & S_IWGRP) ? 'w' : '-';
    out[6] = (m & S_IXGRP) ? 'x' : '-';
    out[7] = (m & S_IROTH) ? 'r' : '-';
    out[8] = (m & S_IWOTH) ? 'w' : '-';
    out[9] = (m & S_IXOTH) ? 'x' : '-';
    out[10] = '\0';
}

static int list_dir(const char *path, int show_all, int long_fmt, int one_col, int icons) {
    DIR *d = opendir(path);
    if (!d) {
        struct stat st;
        if (lstat(path, &st) == 0) {
            es_ls_item it;
            memset(&it, 0, sizeof(it));
            it.name = (char *)path;
            it.lst = st;
            it.is_dir = S_ISDIR(st.st_mode);
            it.is_link = S_ISLNK(st.st_mode);
            it.is_exec = !it.is_dir && !it.is_link && (st.st_mode & 0111);
            if (icons) {
                printf("%s%s %s%s\n", ls_color(&it), lsd_icon(&it), it.name, ES_COL_RESET);
            } else {
                printf("%s%s%s\n", ls_color(&it), it.name, ES_COL_RESET);
            }
            return ES_EXIT_OK;
        }
        fprintf(stderr, "ls: %s: %s\n", path, strerror(errno));
        return ES_EXIT_FAIL;
    }

    size_t cap = 64, count = 0;
    es_ls_item *items = malloc(sizeof(es_ls_item) * cap);
    if (!items) {
        closedir(d);
        return ES_EXIT_FAIL;
    }
    struct dirent *de;
    while ((de = readdir(d))) {
        if (!show_all && de->d_name[0] == '.') {
            continue;
        }
        if (count >= cap) {
            size_t ncap = cap * 2;
            es_ls_item *tmp = realloc(items, sizeof(es_ls_item) * ncap);
            if (!tmp) break;
            items = tmp;
            cap = ncap;
        }
        es_ls_item *it = &items[count];
        memset(it, 0, sizeof(*it));
        it->name = strdup(de->d_name);
        if (!it->name) break;
        char full[ES_MAX_PATH];
        snprintf(full, sizeof(full), "%s/%s", path, de->d_name);
        if (lstat(full, &it->lst) == 0) {
            it->is_dir = S_ISDIR(it->lst.st_mode);
            it->is_link = S_ISLNK(it->lst.st_mode);
            it->is_exec = !it->is_dir && !it->is_link && (it->lst.st_mode & 0111);
        }
        count++;
    }
    closedir(d);

    qsort(items, count, sizeof(es_ls_item), cmp_ls);

    if (long_fmt && count > 0) {
        size_t max_user_w = 0;
        size_t max_group_w = 0;
        size_t max_size_w = 0;
        char (*users)[64] = calloc(count, sizeof(*users));
        char (*groups)[64] = calloc(count, sizeof(*groups));
        char (*sizes)[32] = calloc(count, sizeof(*sizes));
        char (*dates)[40] = calloc(count, sizeof(*dates));
        time_t now = time(NULL);
        for (size_t i = 0; i < count; i++) {
            es_ls_item *it = &items[i];
            struct passwd *pw = getpwuid(it->lst.st_uid);
            struct group *gr = getgrgid(it->lst.st_gid);
            if (pw && pw->pw_name) {
                snprintf(users[i], sizeof(users[i]), "%s", pw->pw_name);
            } else {
                snprintf(users[i], sizeof(users[i]), "%u", (unsigned)it->lst.st_uid);
            }
            if (gr && gr->gr_name) {
                snprintf(groups[i], sizeof(groups[i]), "%s", gr->gr_name);
            } else {
                snprintf(groups[i], sizeof(groups[i]), "%u", (unsigned)it->lst.st_gid);
            }
            size_t ul = strlen(users[i]);
            size_t gl = strlen(groups[i]);
            if (ul > max_user_w) max_user_w = ul;
            if (gl > max_group_w) max_group_w = gl;

            double sz = (double)it->lst.st_size;
            if (sz < 1024.0) {
                snprintf(sizes[i], sizeof(sizes[i]), "%lld B", (long long)it->lst.st_size);
            } else if (sz < 1024.0 * 1024.0) {
                double kb = sz / 1024.0;
                if (kb < 10.0) snprintf(sizes[i], sizeof(sizes[i]), "%.1f KB", kb);
                else snprintf(sizes[i], sizeof(sizes[i]), "%.0f KB", kb);
            } else if (sz < 1024.0 * 1024.0 * 1024.0) {
                double mb = sz / (1024.0 * 1024.0);
                if (mb < 10.0) snprintf(sizes[i], sizeof(sizes[i]), "%.1f MB", mb);
                else snprintf(sizes[i], sizeof(sizes[i]), "%.0f MB", mb);
            } else {
                double gb = sz / (1024.0 * 1024.0 * 1024.0);
                if (gb < 10.0) snprintf(sizes[i], sizeof(sizes[i]), "%.1f GB", gb);
                else snprintf(sizes[i], sizeof(sizes[i]), "%.0f GB", gb);
            }
            size_t sl = strlen(sizes[i]);
            if (sl > max_size_w) max_size_w = sl;

            struct tm *tm = localtime(&it->lst.st_mtime);
            if (tm) {
                strftime(dates[i], sizeof(dates[i]), "%a %b %e %H:%M:%S %Y", tm);
            } else {
                strcpy(dates[i], "?");
            }
        }
        for (size_t i = 0; i < count; i++) {
            es_ls_item *it = &items[i];
            const char *col = ls_color(it);
            const char *ico = icons ? lsd_icon(it) : "";
            char mode[16];
            fmt_mode(it->lst.st_mode, mode);
            for (int k = 0; k < 10 && mode[k]; k++) {
                char ch = mode[k];
                const char *mc = ES_COL_COMMENT;
                if (k == 0) {
                    if (ch == 'd') mc = ES_COL_BLUE;
                    else if (ch == 'l') mc = ES_COL_CYAN;
                    else if (ch == '-') { ch = '.'; mc = ES_COL_COMMENT; }
                    else mc = ES_COL_YELLOW;
                } else if (ch == 'r') {
                    mc = ES_COL_GREEN;
                } else if (ch == 'w') {
                    mc = ES_COL_RED;
                } else if (ch == 'x' || ch == 's' || ch == 't') {
                    mc = ES_COL_YELLOW;
                }
                printf("%s%c", mc, ch);
            }
            printf("%s %-*s %-*s %*s ", ES_COL_RESET,
                   (int)max_user_w, users[i],
                   (int)max_group_w, groups[i],
                   (int)max_size_w, sizes[i]);
            double age = difftime(now, it->lst.st_mtime);
            const char *dc = (age >= 0 && age < 86400.0 * 7.0) ? ES_COL_GREEN : ES_COL_CYAN;
            printf("%s%s%s ", dc, dates[i], ES_COL_RESET);
            if (icons) {
                printf("%s%s %s", col, ico, it->name);
            } else {
                printf("%s%s", col, it->name);
            }
            if (it->is_dir) {
                printf("/");
            } else if (it->is_link) {
                char full[ES_MAX_PATH];
                char target[ES_MAX_PATH];
                snprintf(full, sizeof(full), "%s/%s", path, it->name);
                ssize_t rl = readlink(full, target, sizeof(target) - 1);
                if (rl > 0) {
                    target[rl] = '\0';
                    printf("%s@ %s⇒%s %s", ES_COL_RESET, ES_COL_COMMENT, ES_COL_RESET, target);
                }
            }
            printf("%s\n", ES_COL_RESET);
        }
        free(users);
        free(groups);
        free(sizes);
        free(dates);
    } else if (one_col || !isatty(STDOUT_FILENO)) {
        for (size_t i = 0; i < count; i++) {
            es_ls_item *it = &items[i];
            const char *col = ls_color(it);
            const char *ico = icons ? lsd_icon(it) : "";
            if (icons) {
                printf("%s%s %s%s\n", col, ico, it->name, ES_COL_RESET);
            } else {
                printf("%s%s%s\n", col, it->name, ES_COL_RESET);
            }
        }
    } else if (count > 0) {
        int cols_term = term_cols();
        int *widths = malloc(sizeof(int) * count);
        int icon_w = icons ? 2 : 0;
        for (size_t i = 0; i < count; i++) {
            int wl = 0;
            for (const unsigned char *s = (const unsigned char *)items[i].name; *s; s++) {
                if ((*s & 0xC0) != 0x80) {
                    wl++;
                }
            }
            widths[i] = icon_w + wl;
        }
        size_t best_cols = 1;
        size_t best_rows = count;
        int *col_w = malloc(sizeof(int) * (count + 1));
        for (size_t nc = count; nc >= 1; nc--) {
            size_t nr = (count + nc - 1) / nc;
            int total_w = 0;
            for (size_t c = 0; c < nc; c++) {
                int mx = 0;
                for (size_t r = 0; r < nr; r++) {
                    size_t idx = c * nr + r;
                    if (idx < count && widths[idx] > mx) {
                        mx = widths[idx];
                    }
                }
                total_w += mx + (c + 1 < nc ? 2 : 0);
                if (total_w > cols_term) {
                    break;
                }
            }
            if (total_w <= cols_term) {
                best_cols = nc;
                best_rows = nr;
                break;
            }
        }
        for (size_t c = 0; c < best_cols; c++) {
            int mx = 0;
            for (size_t r = 0; r < best_rows; r++) {
                size_t idx = c * best_rows + r;
                if (idx < count && widths[idx] > mx) {
                    mx = widths[idx];
                }
            }
            col_w[c] = mx;
        }
        for (size_t r = 0; r < best_rows; r++) {
            for (size_t c = 0; c < best_cols; c++) {
                size_t idx = c * best_rows + r;
                if (idx >= count) {
                    continue;
                }
                es_ls_item *it = &items[idx];
                const char *col = ls_color(it);
                const char *ico = icons ? lsd_icon(it) : "";
                if (icons) {
                    printf("%s%s %s%s", col, ico, it->name, ES_COL_RESET);
                } else {
                    printf("%s%s%s", col, it->name, ES_COL_RESET);
                }
                int pad = col_w[c] - widths[idx];
                if (c + 1 < best_cols && (c + 1) * best_rows + r < count) {
                    printf("%*s  ", pad, "");
                }
            }
            putchar('\n');
        }
        free(col_w);
        free(widths);
    }
    for (size_t i = 0; i < count; i++) {
        free(items[i].name);
    }
    free(items);
    return ES_EXIT_OK;
}

static int es_run_ls(int argc, char **argv) {
    int show_all = 0, long_fmt = 0, one_col = 0;
    int icons = g_es.ls_icons_enabled;
    const char *targets[ES_MAX_ARGS];
    int tcount = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            printf("usage: ls [options] [path...]\n\n");
            printf("  -a, -A                    Show hidden entries\n");
            printf("  -l                        Long listing format\n");
            printf("  -1                        One entry per line\n");
            printf("  --icons / --no-icons      Enable or disable icons\n");
            printf("  -h, --help                Show this help\n");
            return ES_EXIT_OK;
        }
        if (strcmp(argv[i], "--no-icons") == 0) icons = 0;
        else if (strcmp(argv[i], "--icons") == 0) icons = 1;
        else if (argv[i][0] == '-' && argv[i][1] != '\0') {
            for (const char *f = argv[i] + 1; *f; f++) {
                if (*f == 'a' || *f == 'A') show_all = 1;
                else if (*f == 'l') long_fmt = 1;
                else if (*f == '1') one_col = 1;
            }
        } else if (tcount < ES_MAX_ARGS) {
            targets[tcount++] = argv[i];
        }
    }
    if (tcount == 0) {
        return list_dir(".", show_all, long_fmt, one_col, icons);
    }
    int rc = ES_EXIT_OK;
    for (int i = 0; i < tcount; i++) {
        if (tcount > 1) {
            printf("%s:\n", targets[i]);
        }
        if (list_dir(targets[i], show_all, long_fmt, one_col, icons) != 0) {
            rc = ES_EXIT_FAIL;
        }
    }
    return rc;
}

static int bi_pwd(void) {
    char cwd[ES_MAX_PATH];
    if (!getcwd(cwd, sizeof(cwd))) {
        perror("pwd");
        return ES_EXIT_FAIL;
    }
    printf("%s\n", cwd);
    return ES_EXIT_OK;
}

static int bi_exit(int argc, char **argv) {
    g_es.should_exit = 1;
    g_es.exit_code = argc >= 2 ? atoi(argv[1]) : g_es.last_status;
    return g_es.exit_code;
}

static int es_hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int es_emit_escaped(const char *s, int *stop, int (*emit)(char, void *), void *ctx) {
    for (const char *p = s; *p; p++) {
        if (*p == '\\' && p[1]) {
            p++;
            char c = *p;
            if (c == 'n') emit('\n', ctx);
            else if (c == 'r') emit('\r', ctx);
            else if (c == 't') emit('\t', ctx);
            else if (c == 'a') emit('\a', ctx);
            else if (c == 'b') emit('\b', ctx);
            else if (c == 'f') emit('\f', ctx);
            else if (c == 'v') emit('\v', ctx);
            else if (c == 'e' || c == 'E') emit('\x1b', ctx);
            else if (c == '\\') emit('\\', ctx);
            else if (c == 'c') {
                if (stop) *stop = 1;
                return 0;
            } else if (c == 'x') {
                int h1 = es_hex_val(p[1]);
                if (h1 >= 0) {
                    p++;
                    int h2 = es_hex_val(p[1]);
                    if (h2 >= 0) {
                        p++;
                        emit((char)((h1 << 4) | h2), ctx);
                    } else {
                        emit((char)h1, ctx);
                    }
                } else {
                    emit('\\', ctx);
                    emit('x', ctx);
                }
            } else if (c == '0') {
                int val = 0, digits = 0;
                while (digits < 3 && p[1] >= '0' && p[1] <= '7') {
                    val = val * 8 + (p[1] - '0');
                    p++;
                    digits++;
                }
                emit((char)val, ctx);
            } else {
                emit('\\', ctx);
                emit(c, ctx);
            }
        } else {
            emit(*p, ctx);
        }
    }
    return 0;
}

static int es_emit_stdout(char c, void *ctx) {
    (void)ctx;
    return fputc((unsigned char)c, stdout);
}

static int bi_echo(int argc, char **argv) {
    int newline = 1, sep = 1, interp = 0, i = 1;
    while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
        if (strcmp(argv[i], "--") == 0) {
            i++;
            break;
        }
        int valid = 1;
        for (int k = 1; argv[i][k]; k++) {
            if (argv[i][k] != 'n' && argv[i][k] != 's' && argv[i][k] != 'e' && argv[i][k] != 'E') {
                valid = 0;
                break;
            }
        }
        if (!valid) {
            break;
        }
        for (int k = 1; argv[i][k]; k++) {
            if (argv[i][k] == 'n') newline = 0;
            else if (argv[i][k] == 's') sep = 0;
            else if (argv[i][k] == 'e') interp = 1;
            else if (argv[i][k] == 'E') interp = 0;
        }
        i++;
    }
    int first = i, stop = 0;
    for (; i < argc && !stop; i++) {
        if (sep && i > first) {
            putchar(' ');
        }
        if (interp) {
            es_emit_escaped(argv[i], &stop, es_emit_stdout, NULL);
        } else {
            fputs(argv[i], stdout);
        }
    }
    if (newline && !stop) {
        putchar('\n');
    }
    fflush(stdout);
    return ES_EXIT_OK;
}

static int bi_set(int argc, char **argv) {
    if (argc == 1) {
        for (int i = 0; i < g_es.var_count; i++) {
            printf("%s = %s\n", g_es.vars[i].name, g_es.vars[i].value);
        }
        return ES_EXIT_OK;
    }
    int do_export = 0, do_erase = 0, do_query = 0, idx = 1;
    while (idx < argc && argv[idx][0] == '-' && argv[idx][1] != '\0') {
        const char *fl = argv[idx];
        if (strcmp(fl, "--") == 0) {
            idx++;
            break;
        }
        if (strcmp(fl, "--export") == 0 || strcmp(fl, "--global") == 0 ||
            strcmp(fl, "--local") == 0 || strcmp(fl, "--universal") == 0) {
            if (strcmp(fl, "--export") == 0) do_export = 1;
            idx++;
            continue;
        }
        if (strcmp(fl, "--erase") == 0) {
            do_erase = 1;
            idx++;
            continue;
        }
        if (strcmp(fl, "--query") == 0) {
            do_query = 1;
            idx++;
            continue;
        }
        int valid = 1;
        for (int k = 1; fl[k]; k++) {
            char c = fl[k];
            if (c != 'x' && c != 'g' && c != 'l' && c != 'U' && c != 'u' && c != 'e' && c != 'q') {
                valid = 0;
                break;
            }
        }
        if (!valid) {
            break;
        }
        for (int k = 1; fl[k]; k++) {
            if (fl[k] == 'x') do_export = 1;
            else if (fl[k] == 'e') do_erase = 1;
            else if (fl[k] == 'q') do_query = 1;
        }
        idx++;
    }
    if (do_erase) {
        for (int i = idx; i < argc; i++) {
            es_unset_var(argv[i]);
        }
        return ES_EXIT_OK;
    }
    if (do_query) {
        if (idx >= argc) {
            return ES_EXIT_FAIL;
        }
        for (int i = idx; i < argc; i++) {
            char *v = es_get_var(argv[i]);
            if (!v || !*v) {
                return ES_EXIT_FAIL;
            }
        }
        return ES_EXIT_OK;
    }
    if (idx >= argc) {
        return ES_EXIT_SYNTAX;
    }
    const char *name = argv[idx];
    if (idx + 1 < argc && strcmp(argv[idx + 1], "=") == 0) {
        char *val = join_args(argc, argv, idx + 2);
        es_set_var(name, val, do_export);
        free(val);
        return ES_EXIT_OK;
    }
    char *eq = strchr(argv[idx], '=');
    if (eq) {
        *eq = '\0';
        es_set_var(argv[idx], eq + 1, do_export);
        *eq = '=';
        return ES_EXIT_OK;
    }
    if (idx + 1 < argc) {
        char *val = join_args(argc, argv, idx + 1);
        es_set_var(name, val, do_export);
        free(val);
        return ES_EXIT_OK;
    }
    es_set_var(name, "", do_export);
    return ES_EXIT_OK;
}

static int bi_export(int argc, char **argv) {
    if (argc == 1) {
        for (char **e = environ; *e; e++) {
            printf("export %s\n", *e);
        }
        return ES_EXIT_OK;
    }
    if (argc >= 3 && strcmp(argv[2], "=") == 0) {
        char *val = join_args(argc, argv, 3);
        es_set_var(argv[1], val, 1);
        free(val);
        return ES_EXIT_OK;
    }
    for (int i = 1; i < argc; i++) {
        char *eq = strchr(argv[i], '=');
        if (eq) {
            *eq = '\0';
            es_set_var(argv[i], eq + 1, 1);
            *eq = '=';
        } else {
            char *val = es_get_var(argv[i]);
            es_set_var(argv[i], val ? val : "", 1);
        }
    }
    return ES_EXIT_OK;
}

static int bi_alias(int argc, char **argv) {
    if (argc == 1) {
        for (int i = 0; i < g_es.alias_count; i++) {
            printf("alias %s = '%s'\n", g_es.aliases[i].name, g_es.aliases[i].value);
        }
        return ES_EXIT_OK;
    }
    if (argc >= 3 && strcmp(argv[2], "=") == 0) {
        char *val = join_args(argc, argv, 3);
        es_set_alias(argv[1], val);
        free(val);
        return ES_EXIT_OK;
    }
    char *eq = strchr(argv[1], '=');
    if (eq) {
        *eq = '\0';
        char *rest = argc > 2 ? join_args(argc, argv, 2) : NULL;
        if (rest) {
            size_t l = strlen(eq + 1) + strlen(rest) + 2;
            char *full = malloc(l);
            snprintf(full, l, "%s %s", eq + 1, rest);
            es_set_alias(argv[1], full);
            free(full);
            free(rest);
        } else {
            es_set_alias(argv[1], eq + 1);
        }
        *eq = '=';
        return ES_EXIT_OK;
    }
    if (argc >= 3) {
        char *val = join_args(argc, argv, 2);
        es_set_alias(argv[1], val);
        free(val);
        return ES_EXIT_OK;
    }
    char *al = es_get_alias(argv[1]);
    if (al) {
        printf("alias %s = '%s'\n", argv[1], al);
        return ES_EXIT_OK;
    }
    return ES_EXIT_FAIL;
}

static int bi_test(int argc, char **argv) {
    int end = argc;
    if (argc > 0 && strcmp(argv[0], "[") == 0) {
        if (argc < 2 || strcmp(argv[argc - 1], "]") != 0) {
            fprintf(stderr, "[: missing ]\n");
            return 2;
        }
        end = argc - 1;
    }
    if (end < 2) {
        return ES_EXIT_FAIL;
    }
    int neg = 0, idx = 1;
    while (idx < end && strcmp(argv[idx], "!") == 0) {
        neg = !neg;
        idx++;
    }
    int rem = end - idx, res = 0;
    if (rem == 1) {
        res = (argv[idx][0] != '\0');
    } else if (rem == 2) {
        const char *op = argv[idx], *arg = argv[idx + 1];
        struct stat st, lst;
        if (strcmp(op, "-n") == 0) res = (arg[0] != '\0');
        else if (strcmp(op, "-z") == 0) res = (arg[0] == '\0');
        else if (strcmp(op, "-e") == 0) res = (stat(arg, &st) == 0);
        else if (strcmp(op, "-f") == 0) res = (stat(arg, &st) == 0 && S_ISREG(st.st_mode));
        else if (strcmp(op, "-d") == 0) res = (stat(arg, &st) == 0 && S_ISDIR(st.st_mode));
        else if (strcmp(op, "-L") == 0 || strcmp(op, "-h") == 0) res = (lstat(arg, &lst) == 0 && S_ISLNK(lst.st_mode));
        else if (strcmp(op, "-r") == 0) res = (access(arg, R_OK) == 0);
        else if (strcmp(op, "-w") == 0) res = (access(arg, W_OK) == 0);
        else if (strcmp(op, "-x") == 0) res = (access(arg, X_OK) == 0);
        else if (strcmp(op, "-s") == 0) res = (stat(arg, &st) == 0 && st.st_size > 0);
        else if (strcmp(op, "-p") == 0) res = (stat(arg, &st) == 0 && S_ISFIFO(st.st_mode));
        else if (strcmp(op, "-S") == 0) res = (stat(arg, &st) == 0 && S_ISSOCK(st.st_mode));
        else if (strcmp(op, "-b") == 0) res = (stat(arg, &st) == 0 && S_ISBLK(st.st_mode));
        else if (strcmp(op, "-c") == 0) res = (stat(arg, &st) == 0 && S_ISCHR(st.st_mode));
        else if (strcmp(op, "-O") == 0) res = (stat(arg, &st) == 0 && st.st_uid == geteuid());
        else if (strcmp(op, "-G") == 0) res = (stat(arg, &st) == 0 && st.st_gid == getegid());
    } else if (rem == 3) {
        const char *a = argv[idx], *op = argv[idx + 1], *b = argv[idx + 2];
        struct stat sa, sb;
        if (strcmp(op, "=") == 0 || strcmp(op, "==") == 0) res = (strcmp(a, b) == 0);
        else if (strcmp(op, "!=") == 0) res = (strcmp(a, b) != 0);
        else if (strcmp(op, "<") == 0) res = (strcmp(a, b) < 0);
        else if (strcmp(op, ">") == 0) res = (strcmp(a, b) > 0);
        else if (strcmp(op, "-eq") == 0) res = (strtoll(a, NULL, 0) == strtoll(b, NULL, 0));
        else if (strcmp(op, "-ne") == 0) res = (strtoll(a, NULL, 0) != strtoll(b, NULL, 0));
        else if (strcmp(op, "-lt") == 0) res = (strtoll(a, NULL, 0) < strtoll(b, NULL, 0));
        else if (strcmp(op, "-gt") == 0) res = (strtoll(a, NULL, 0) > strtoll(b, NULL, 0));
        else if (strcmp(op, "-le") == 0 || strcmp(op, "<=") == 0) res = (strtoll(a, NULL, 0) <= strtoll(b, NULL, 0));
        else if (strcmp(op, "-ge") == 0 || strcmp(op, ">=") == 0) res = (strtoll(a, NULL, 0) >= strtoll(b, NULL, 0));
        else if (strcmp(op, "-nt") == 0) res = (stat(a, &sa) == 0 && stat(b, &sb) == 0 && sa.st_mtime > sb.st_mtime);
        else if (strcmp(op, "-ot") == 0) res = (stat(a, &sa) == 0 && stat(b, &sb) == 0 && sa.st_mtime < sb.st_mtime);
        else if (strcmp(op, "-ef") == 0) res = (stat(a, &sa) == 0 && stat(b, &sb) == 0 && sa.st_dev == sb.st_dev && sa.st_ino == sb.st_ino);
    }
    if (neg) res = !res;
    return res ? ES_EXIT_OK : ES_EXIT_FAIL;
}

typedef struct {
    char *buf;
    size_t len;
    size_t cap;
} es_pbuf;

static void es_pbuf_push(es_pbuf *b, const char *s, size_t n) {
    if (b->len + n + 1 > b->cap) {
        size_t nc = b->cap ? b->cap * 2 : 128;
        while (nc < b->len + n + 1) nc *= 2;
        char *nb = realloc(b->buf, nc);
        if (!nb) return;
        b->buf = nb;
        b->cap = nc;
    }
    memcpy(b->buf + b->len, s, n);
    b->len += n;
    b->buf[b->len] = '\0';
}

static int es_pbuf_emit(char c, void *ctx) {
    es_pbuf_push((es_pbuf *)ctx, &c, 1);
    return (unsigned char)c;
}

static int bi_printf(int argc, char **argv) {
    const char *dest_var = NULL;
    int i = 1;
    if (i + 1 < argc && strcmp(argv[i], "-v") == 0) {
        dest_var = argv[i + 1];
        i += 2;
    }
    if (i < argc && strcmp(argv[i], "--") == 0) {
        i++;
    }
    if (i >= argc) {
        fprintf(stderr, "printf: usage: printf [-v var] format [arguments]\n");
        return ES_EXIT_SYNTAX;
    }
    const char *fmt = argv[i++];
    int argi = i;
    int rc = ES_EXIT_OK;
    int stop = 0;
    es_pbuf out = { NULL, 0, 0 };
    do {
        int start_argi = argi;
        for (const char *p = fmt; *p && !stop; p++) {
            if (*p == '\\' && p[1]) {
                char tmp[8];
                size_t tl = 0;
                if (p[1] == '0') {
                    p++;
                    int val = 0, digits = 0;
                    while (digits < 3 && p[1] >= '0' && p[1] <= '7') {
                        val = val * 8 + (p[1] - '0');
                        p++;
                        digits++;
                    }
                    char ch = (char)val;
                    es_pbuf_push(&out, &ch, 1);
                } else if (p[1] == 'x') {
                    p++;
                    int h1 = es_hex_val(p[1]);
                    if (h1 >= 0) {
                        p++;
                        int h2 = es_hex_val(p[1]);
                        if (h2 >= 0) {
                            p++;
                            char ch = (char)((h1 << 4) | h2);
                            es_pbuf_push(&out, &ch, 1);
                        } else {
                            char ch = (char)h1;
                            es_pbuf_push(&out, &ch, 1);
                        }
                    } else {
                        es_pbuf_push(&out, "\\x", 2);
                    }
                } else {
                    tmp[tl++] = *p++;
                    tmp[tl++] = *p;
                    tmp[tl] = '\0';
                    es_emit_escaped(tmp, &stop, es_pbuf_emit, &out);
                }
                continue;
            }
            if (*p != '%') {
                es_pbuf_push(&out, p, 1);
                continue;
            }
            p++;
            if (*p == '%') {
                es_pbuf_push(&out, "%", 1);
                continue;
            }
            char spec[64];
            size_t sl = 0;
            spec[sl++] = '%';
            while (*p && strchr("-+ #0", *p) && sl < sizeof(spec) - 4) spec[sl++] = *p++;
            while (*p && isdigit((unsigned char)*p) && sl < sizeof(spec) - 4) spec[sl++] = *p++;
            if (*p == '.' && sl < sizeof(spec) - 4) {
                spec[sl++] = *p++;
                while (*p && isdigit((unsigned char)*p) && sl < sizeof(spec) - 4) spec[sl++] = *p++;
            }
            char conv = *p;
            if (!conv) break;
            const char *arg = (argi < argc) ? argv[argi++] : "";
            char chunk[1024];
            if (conv == 's') {
                spec[sl++] = 's';
                spec[sl] = '\0';
                int n = snprintf(chunk, sizeof(chunk), spec, arg);
                if (n > 0) es_pbuf_push(&out, chunk, (size_t)(n < (int)sizeof(chunk) ? n : (int)sizeof(chunk) - 1));
            } else if (conv == 'c') {
                char ch = arg[0];
                es_pbuf_push(&out, &ch, 1);
            } else if (conv == 'd' || conv == 'i') {
                spec[sl++] = 'l'; spec[sl++] = 'l'; spec[sl++] = conv; spec[sl] = '\0';
                char *ep = NULL;
                long long v = arg[0] ? strtoll(arg, &ep, 0) : 0;
                if (arg[0] && ep && *ep != '\0') rc = ES_EXIT_FAIL;
                int n = snprintf(chunk, sizeof(chunk), spec, v);
                if (n > 0) es_pbuf_push(&out, chunk, (size_t)(n < (int)sizeof(chunk) ? n : (int)sizeof(chunk) - 1));
            } else if (conv == 'u' || conv == 'x' || conv == 'X' || conv == 'o') {
                spec[sl++] = 'l'; spec[sl++] = 'l'; spec[sl++] = conv; spec[sl] = '\0';
                char *ep = NULL;
                unsigned long long v = arg[0] ? strtoull(arg, &ep, 0) : 0;
                if (arg[0] && ep && *ep != '\0') rc = ES_EXIT_FAIL;
                int n = snprintf(chunk, sizeof(chunk), spec, v);
                if (n > 0) es_pbuf_push(&out, chunk, (size_t)(n < (int)sizeof(chunk) ? n : (int)sizeof(chunk) - 1));
            } else if (conv == 'f' || conv == 'F' || conv == 'e' || conv == 'E' || conv == 'g' || conv == 'G') {
                spec[sl++] = conv; spec[sl] = '\0';
                char *ep = NULL;
                double v = arg[0] ? strtod(arg, &ep) : 0.0;
                if (arg[0] && ep && *ep != '\0') rc = ES_EXIT_FAIL;
                int n = snprintf(chunk, sizeof(chunk), spec, v);
                if (n > 0) es_pbuf_push(&out, chunk, (size_t)(n < (int)sizeof(chunk) ? n : (int)sizeof(chunk) - 1));
            } else {
                es_pbuf_push(&out, "%", 1);
                es_pbuf_push(&out, &conv, 1);
            }
        }
        if (argi == start_argi) break;
    } while (argi < argc && !stop);
    if (dest_var && dest_var[0]) {
        es_set_var(dest_var, out.buf ? out.buf : "", 0);
    } else if (out.buf && out.len > 0) {
        fwrite(out.buf, 1, out.len, stdout);
        fflush(stdout);
    }
    free(out.buf);
    return rc;
}

static int bi_command(int argc, char **argv) {
    int mode_v = 0, mode_V = 0, i = 1;
    while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
        if (strcmp(argv[i], "--") == 0) { i++; break; }
        int valid = 1;
        for (int k = 1; argv[i][k]; k++) {
            if (argv[i][k] == 'v') mode_v = 1;
            else if (argv[i][k] == 'V') mode_V = 1;
            else if (argv[i][k] == 'p') {}
            else { valid = 0; break; }
        }
        if (!valid) break;
        i++;
    }
    if (i >= argc) return ES_EXIT_OK;
    if (mode_v || mode_V) {
        int rc = ES_EXIT_OK;
        for (; i < argc; i++) {
            const char *name = argv[i];
            if (es_is_builtin(name)) {
                if (mode_V) printf("%s is a shell builtin\n", name);
                else printf("%s\n", name);
            } else if (es_get_func(name)) {
                if (mode_V) printf("%s is a shell function\n", name);
                else printf("%s\n", name);
            } else {
                char *p = es_find_in_path(name);
                if (p) {
                    if (mode_V) printf("%s is %s\n", name, p);
                    else printf("%s\n", p);
                    free(p);
                } else {
                    if (mode_V) fprintf(stderr, "command: %s: not found\n", name);
                    rc = ES_EXIT_FAIL;
                }
            }
        }
        fflush(stdout);
        return rc;
    }
    char *path = es_find_in_path(argv[i]);
    if (!path) {
        fprintf(stderr, "command: %s: not found\n", argv[i]);
        return 127;
    }
    pid_t pid = fork();
    if (pid == 0) {
        execv(path, &argv[i]);
        _exit(126);
    }
    free(path);
    if (pid < 0) return ES_EXIT_FAIL;
    int st = 0;
    if (es_waitpid_retry(pid, &st, 0) < 0) return ES_EXIT_FAIL;
    if (WIFEXITED(st)) return WEXITSTATUS(st);
    if (WIFSIGNALED(st)) return 128 + WTERMSIG(st);
    return ES_EXIT_FAIL;
}

static int es_ulimit_print_one(int res, unsigned long long div, int hard) {
    struct rlimit rl;
    if (getrlimit(res, &rl) != 0) {
        fprintf(stderr, "ulimit: %s\n", strerror(errno));
        return ES_EXIT_FAIL;
    }
    rlim_t val = hard ? rl.rlim_max : rl.rlim_cur;
    if (val == RLIM_INFINITY) {
        printf("unlimited\n");
    } else {
        printf("%llu\n", (unsigned long long)(val / (div > 0 ? div : 1)));
    }
    return ES_EXIT_OK;
}

static int es_ulimit_set_one(int res, unsigned long long mult, int set_hard, int set_soft, const char *arg) {
    struct rlimit rl;
    if (getrlimit(res, &rl) != 0) {
        fprintf(stderr, "ulimit: %s\n", strerror(errno));
        return ES_EXIT_FAIL;
    }
    rlim_t nv;
    if (strcmp(arg, "unlimited") == 0) {
        nv = RLIM_INFINITY;
    } else {
        char *ep = NULL;
        unsigned long long raw = strtoull(arg, &ep, 10);
        if (!arg[0] || !ep || *ep != '\0') {
            fprintf(stderr, "ulimit: %s: invalid number\n", arg);
            return ES_EXIT_FAIL;
        }
        nv = (rlim_t)(raw * (mult > 0 ? mult : 1));
    }
    if (set_soft) rl.rlim_cur = nv;
    if (set_hard) rl.rlim_max = nv;
    if (setrlimit(res, &rl) != 0) {
        fprintf(stderr, "ulimit: cannot modify limit: %s\n", strerror(errno));
        return ES_EXIT_FAIL;
    }
    return ES_EXIT_OK;
}

static int bi_ulimit(int argc, char **argv) {
    static const struct {
        char flag;
        int res;
        unsigned long long scale;
        const char *label;
    } opts[] = {
        { 'c', RLIMIT_CORE, 512, "core file size              (blocks, -c) " },
        { 'd', RLIMIT_DATA, 1024, "data seg size               (kbytes, -d) " },
#ifdef RLIMIT_NICE
        { 'e', RLIMIT_NICE, 1, "scheduling priority                 (-e) " },
#endif
        { 'f', RLIMIT_FSIZE, 512, "file size                   (blocks, -f) " },
#ifdef RLIMIT_SIGPENDING
        { 'i', RLIMIT_SIGPENDING, 1, "pending signals                     (-i) " },
#endif
#ifdef RLIMIT_MEMLOCK
        { 'l', RLIMIT_MEMLOCK, 1024, "max locked memory           (kbytes, -l) " },
#endif
#ifdef RLIMIT_RSS
        { 'm', RLIMIT_RSS, 1024, "max memory size             (kbytes, -m) " },
#endif
        { 'n', RLIMIT_NOFILE, 1, "open files                          (-n) " },
#ifdef RLIMIT_MSGQUEUE
        { 'q', RLIMIT_MSGQUEUE, 1, "POSIX message queues         (bytes, -q) " },
#endif
#ifdef RLIMIT_RTPRIO
        { 'r', RLIMIT_RTPRIO, 1, "real-time priority                  (-r) " },
#endif
        { 's', RLIMIT_STACK, 1024, "stack size                  (kbytes, -s) " },
        { 't', RLIMIT_CPU, 1, "cpu time                   (seconds, -t) " },
#ifdef RLIMIT_NPROC
        { 'u', RLIMIT_NPROC, 1, "max user processes                  (-u) " },
#endif
        { 'v', RLIMIT_AS, 1024, "virtual memory              (kbytes, -v) " },
#ifdef RLIMIT_LOCKS
        { 'x', RLIMIT_LOCKS, 1, "file locks                          (-x) " },
#endif
        { 0, 0, 0, NULL }
    };
    int hard = 0, soft = 0, all = 0;
    char req = 'f';
    int i = 1;
    while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
        if (strcmp(argv[i], "--") == 0) { i++; break; }
        for (int k = 1; argv[i][k]; k++) {
            char c = argv[i][k];
            if (c == 'H') hard = 1;
            else if (c == 'S') soft = 1;
            else if (c == 'a') all = 1;
            else if (c == 'p') req = 'p';
            else req = c;
        }
        i++;
    }
    if (all) {
        for (int j = 0; opts[j].flag; j++) {
            struct rlimit rl;
            if (getrlimit(opts[j].res, &rl) == 0) {
                rlim_t val = hard ? rl.rlim_max : rl.rlim_cur;
                printf("%s", opts[j].label);
                if (val == RLIM_INFINITY) printf("unlimited\n");
                else printf("%llu\n", (unsigned long long)(val / opts[j].scale));
            }
        }
        printf("pipe size                (512 bytes, -p) 8\n");
        return ES_EXIT_OK;
    }
    if (req == 'p') {
        if (i < argc) return ES_EXIT_FAIL;
        printf("8\n");
        return ES_EXIT_OK;
    }
    for (int j = 0; opts[j].flag; j++) {
        if (opts[j].flag == req) {
            if (i < argc) {
                int sh = hard, ss = soft;
                if (!sh && !ss) { sh = 1; ss = 1; }
                return es_ulimit_set_one(opts[j].res, opts[j].scale, sh, ss, argv[i]);
            }
            return es_ulimit_print_one(opts[j].res, opts[j].scale, hard);
        }
    }
    fprintf(stderr, "ulimit: -%c: invalid option\n", req);
    return ES_EXIT_FAIL;
}

static int bi_umask(int argc, char **argv) {
    int sym = 0, i = 1;
    if (i < argc && strcmp(argv[i], "-S") == 0) { sym = 1; i++; }
    if (i >= argc) {
        mode_t cur = umask(0);
        umask(cur);
        if (sym) {
            printf("u=%s%s%s,g=%s%s%s,o=%s%s%s\n",
                !(cur & 0400) ? "r" : "", !(cur & 0200) ? "w" : "", !(cur & 0100) ? "x" : "",
                !(cur & 0040) ? "r" : "", !(cur & 0020) ? "w" : "", !(cur & 0010) ? "x" : "",
                !(cur & 0004) ? "r" : "", !(cur & 0002) ? "w" : "", !(cur & 0001) ? "x" : "");
        } else {
            printf("%04o\n", (unsigned)(cur & 0777));
        }
        return ES_EXIT_OK;
    }
    char *ep = NULL;
    unsigned long m = strtoul(argv[i], &ep, 8);
    if (!argv[i][0] || !ep || *ep != '\0' || m > 0777) {
        fprintf(stderr, "umask: %s: invalid octal mode\n", argv[i]);
        return ES_EXIT_FAIL;
    }
    umask((mode_t)m);
    return ES_EXIT_OK;
}

static int bi_kill(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "kill: usage: kill [-s sig | -SIG | -l] pid|%%job...\n");
        return ES_EXIT_FAIL;
    }
    int sig = SIGTERM;
    int i = 1;
    if (strcmp(argv[i], "-l") == 0) {
        printf("1) SIGHUP 2) SIGINT 3) SIGQUIT 6) SIGABRT 9) SIGKILL 14) SIGALRM 15) SIGTERM 18) SIGCONT 19) SIGSTOP\n");
        return ES_EXIT_OK;
    }
    if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) {
        const char *sn = argv[i + 1];
        if (strcasecmp(sn, "KILL") == 0 || strcasecmp(sn, "SIGKILL") == 0) sig = SIGKILL;
        else if (strcasecmp(sn, "TERM") == 0 || strcasecmp(sn, "SIGTERM") == 0) sig = SIGTERM;
        else if (strcasecmp(sn, "INT") == 0 || strcasecmp(sn, "SIGINT") == 0) sig = SIGINT;
        else if (strcasecmp(sn, "HUP") == 0 || strcasecmp(sn, "SIGHUP") == 0) sig = SIGHUP;
        else if (strcasecmp(sn, "STOP") == 0 || strcasecmp(sn, "SIGSTOP") == 0) sig = SIGSTOP;
        else if (strcasecmp(sn, "CONT") == 0 || strcasecmp(sn, "SIGCONT") == 0) sig = SIGCONT;
        else if (strcasecmp(sn, "USR1") == 0 || strcasecmp(sn, "SIGUSR1") == 0) sig = SIGUSR1;
        else if (strcasecmp(sn, "USR2") == 0 || strcasecmp(sn, "SIGUSR2") == 0) sig = SIGUSR2;
        else sig = atoi(sn);
        i += 2;
    } else if (argv[i][0] == '-' && argv[i][1] != '\0' && strcmp(argv[i], "--") != 0) {
        const char *sn = argv[i] + 1;
        if (isdigit((unsigned char)sn[0])) sig = atoi(sn);
        else if (strcasecmp(sn, "KILL") == 0 || strcasecmp(sn, "SIGKILL") == 0) sig = SIGKILL;
        else if (strcasecmp(sn, "TERM") == 0 || strcasecmp(sn, "SIGTERM") == 0) sig = SIGTERM;
        else if (strcasecmp(sn, "INT") == 0 || strcasecmp(sn, "SIGINT") == 0) sig = SIGINT;
        else if (strcasecmp(sn, "HUP") == 0 || strcasecmp(sn, "SIGHUP") == 0) sig = SIGHUP;
        else if (strcasecmp(sn, "STOP") == 0 || strcasecmp(sn, "SIGSTOP") == 0) sig = SIGSTOP;
        else if (strcasecmp(sn, "CONT") == 0 || strcasecmp(sn, "SIGCONT") == 0) sig = SIGCONT;
        else if (strcasecmp(sn, "USR1") == 0 || strcasecmp(sn, "SIGUSR1") == 0) sig = SIGUSR1;
        else if (strcasecmp(sn, "USR2") == 0 || strcasecmp(sn, "SIGUSR2") == 0) sig = SIGUSR2;
        i++;
    } else if (strcmp(argv[i], "--") == 0) {
        i++;
    }
    int rc = ES_EXIT_OK;
    for (; i < argc; i++) {
        pid_t pid = 0;
        if (argv[i][0] == '%') {
            int jid = atoi(argv[i] + 1);
            for (int j = 0; j < ES_MAX_JOBS; j++) {
                if (g_es.jobs[j].active && g_es.jobs[j].id == jid) { pid = g_es.jobs[j].pid; break; }
            }
            if (pid <= 0) {
                fprintf(stderr, "kill: %s: no such job\n", argv[i]);
                rc = ES_EXIT_FAIL;
                continue;
            }
        } else {
            pid = (pid_t)atol(argv[i]);
        }
        if (kill(pid, sig) != 0) {
            fprintf(stderr, "kill: (%ld): %s\n", (long)pid, strerror(errno));
            rc = ES_EXIT_FAIL;
        }
    }
    return rc;
}

static int bi_wait(int argc, char **argv) {
    if (argc < 2) {
        int rc = ES_EXIT_OK;
        for (int j = 0; j < ES_MAX_JOBS; j++) {
            if (g_es.jobs[j].active) {
                int st = 0;
                es_waitpid_retry(g_es.jobs[j].pid, &st, 0);
                g_es.jobs[j].active = 0;
                free(g_es.jobs[j].cmd);
                g_es.jobs[j].cmd = NULL;
                rc = WIFEXITED(st) ? WEXITSTATUS(st) : ES_EXIT_FAIL;
            }
        }
        return rc;
    }
    int rc = ES_EXIT_OK;
    for (int i = 1; i < argc; i++) {
        pid_t pid = 0;
        int jidx = -1;
        if (argv[i][0] == '%') {
            int jid = atoi(argv[i] + 1);
            for (int j = 0; j < ES_MAX_JOBS; j++) {
                if (g_es.jobs[j].active && g_es.jobs[j].id == jid) { pid = g_es.jobs[j].pid; jidx = j; break; }
            }
        } else {
            pid = (pid_t)atol(argv[i]);
            for (int j = 0; j < ES_MAX_JOBS; j++) {
                if (g_es.jobs[j].active && g_es.jobs[j].pid == pid) { jidx = j; break; }
            }
        }
        if (pid > 0) {
            int st = 0;
            if (es_waitpid_retry(pid, &st, 0) >= 0) {
                rc = WIFEXITED(st) ? WEXITSTATUS(st) : (WIFSIGNALED(st) ? 128 + WTERMSIG(st) : ES_EXIT_FAIL);
            }
            if (jidx >= 0) {
                g_es.jobs[jidx].active = 0;
                free(g_es.jobs[jidx].cmd);
                g_es.jobs[jidx].cmd = NULL;
            }
        }
    }
    return rc;
}

static int bi_pushd(int argc, char **argv) {
    char oldpwd[ES_MAX_PATH];
    if (!getcwd(oldpwd, sizeof(oldpwd))) return ES_EXIT_FAIL;
    if (argc < 2) {
        if (g_dir_stack_count <= 0) {
            fprintf(stderr, "pushd: no other directory\n");
            return ES_EXIT_FAIL;
        }
        char *top = g_dir_stack[g_dir_stack_count - 1];
        if (cd_to(top) != 0) {
            fprintf(stderr, "pushd: %s: %s\n", top, strerror(errno));
            return ES_EXIT_FAIL;
        }
        g_dir_stack[g_dir_stack_count - 1] = strdup(oldpwd);
        free(top);
    } else {
        if (cd_to(argv[1]) != 0) {
            fprintf(stderr, "pushd: %s: %s\n", argv[1], strerror(errno));
            return ES_EXIT_FAIL;
        }
        if (g_dir_stack_count < 64) {
            g_dir_stack[g_dir_stack_count++] = strdup(oldpwd);
        }
    }
    char cur[ES_MAX_PATH];
    if (getcwd(cur, sizeof(cur))) printf("%s", cur);
    for (int i = g_dir_stack_count - 1; i >= 0; i--) printf(" %s", g_dir_stack[i]);
    putchar('\n');
    return ES_EXIT_OK;
}

static int bi_popd(void) {
    if (g_dir_stack_count <= 0) {
        fprintf(stderr, "popd: directory stack empty\n");
        return ES_EXIT_FAIL;
    }
    char *top = g_dir_stack[--g_dir_stack_count];
    int rc = cd_to(top);
    if (rc != 0) fprintf(stderr, "popd: %s: %s\n", top, strerror(errno));
    free(top);
    if (rc == 0) {
        char cur[ES_MAX_PATH];
        if (getcwd(cur, sizeof(cur))) printf("%s", cur);
        for (int i = g_dir_stack_count - 1; i >= 0; i--) printf(" %s", g_dir_stack[i]);
        putchar('\n');
    }
    return rc == 0 ? ES_EXIT_OK : ES_EXIT_FAIL;
}

static int bi_dirs(void) {
    char cur[ES_MAX_PATH];
    if (getcwd(cur, sizeof(cur))) printf("%s", cur);
    for (int i = g_dir_stack_count - 1; i >= 0; i--) printf(" %s", g_dir_stack[i]);
    putchar('\n');
    return ES_EXIT_OK;
}

static int bi_shift(int argc, char **argv) {
    int n = (argc >= 2) ? atoi(argv[1]) : 1;
    if (n < 0) return ES_EXIT_FAIL;
    char *cnt_s = es_get_var("#");
    int cnt = cnt_s ? atoi(cnt_s) : 0;
    if (n > cnt) return ES_EXIT_FAIL;
    for (int i = 1; i <= cnt - n; i++) {
        char src_k[16], dst_k[16];
        snprintf(src_k, sizeof(src_k), "%d", i + n);
        snprintf(dst_k, sizeof(dst_k), "%d", i);
        char *v = es_get_var(src_k);
        if (v) es_set_var(dst_k, v, 0);
        else es_unset_var(dst_k);
    }
    for (int i = cnt - n + 1; i <= cnt; i++) {
        char k[16];
        snprintf(k, sizeof(k), "%d", i);
        es_unset_var(k);
    }
    char ncnt[16];
    snprintf(ncnt, sizeof(ncnt), "%d", cnt - n);
    es_set_var("#", ncnt, 0);
    return ES_EXIT_OK;
}


static int es_tty_cols(int fd) {
    struct winsize ws;
    if (ioctl(fd, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0) {
        return ws.ws_col;
    }
    return ES_DEFAULT_TERM_COLS;
}

static int es_tty_rows(int fd) {
    struct winsize ws;
    if (ioctl(fd, TIOCGWINSZ, &ws) == 0 && ws.ws_row > 0) {
        return ws.ws_row;
    }
    return 24;
}

#define ES_HL_AUTO 0
#define ES_HL_C 1
#define ES_HL_PY 2
#define ES_HL_SH 3
#define ES_HL_JSON 4
#define ES_HL_MD 5
#define ES_HL_TEXT 6

static int es_hl_detect_lang(const char *path) {
    if (!path || !*path) {
        return ES_HL_AUTO;
    }
    const char *base = es_path_basename(path);
    if (strcasecmp(base, "makefile") == 0 || strcasecmp(base, "gnumakefile") == 0 ||
        strcasecmp(base, "dockerfile") == 0 || strcasecmp(base, ".bashrc") == 0 ||
        strcasecmp(base, ".zshrc") == 0 || strcasecmp(base, ".profile") == 0) {
        return ES_HL_SH;
    }
    const char *dot = strrchr(base, '.');
    if (!dot || dot[1] == '\0') {
        return ES_HL_AUTO;
    }
    const char *ext = dot + 1;
    if (strcasecmp(ext, "c") == 0 || strcasecmp(ext, "h") == 0 ||
        strcasecmp(ext, "cpp") == 0 || strcasecmp(ext, "cc") == 0 ||
        strcasecmp(ext, "cxx") == 0 || strcasecmp(ext, "hpp") == 0 ||
        strcasecmp(ext, "hxx") == 0 || strcasecmp(ext, "java") == 0 ||
        strcasecmp(ext, "cs") == 0 || strcasecmp(ext, "rs") == 0 ||
        strcasecmp(ext, "go") == 0 || strcasecmp(ext, "zig") == 0 ||
        strcasecmp(ext, "js") == 0 || strcasecmp(ext, "jsx") == 0 ||
        strcasecmp(ext, "ts") == 0 || strcasecmp(ext, "tsx") == 0 ||
        strcasecmp(ext, "mjs") == 0 || strcasecmp(ext, "cjs") == 0 ||
        strcasecmp(ext, "kt") == 0 || strcasecmp(ext, "kts") == 0 ||
        strcasecmp(ext, "swift") == 0 || strcasecmp(ext, "php") == 0) {
        return ES_HL_C;
    }
    if (strcasecmp(ext, "py") == 0 || strcasecmp(ext, "rb") == 0 || strcasecmp(ext, "pl") == 0) {
        return ES_HL_PY;
    }
    if (strcasecmp(ext, "sh") == 0 || strcasecmp(ext, "bash") == 0 ||
        strcasecmp(ext, "zsh") == 0 || strcasecmp(ext, "fish") == 0 ||
        strcasecmp(ext, "es") == 0 || strcasecmp(ext, "conf") == 0 ||
        strcasecmp(ext, "ini") == 0 || strcasecmp(ext, "cfg") == 0 ||
        strcasecmp(ext, "toml") == 0 || strcasecmp(ext, "yaml") == 0 ||
        strcasecmp(ext, "yml") == 0 || strcasecmp(ext, "env") == 0) {
        return ES_HL_SH;
    }
    if (strcasecmp(ext, "json") == 0 || strcasecmp(ext, "jsonc") == 0) {
        return ES_HL_JSON;
    }
    if (strcasecmp(ext, "md") == 0 || strcasecmp(ext, "markdown") == 0) {
        return ES_HL_MD;
    }
    if (strcasecmp(ext, "txt") == 0 || strcasecmp(ext, "log") == 0) {
        return ES_HL_TEXT;
    }
    return ES_HL_AUTO;
}

static int es_hl_is_kw(int lang, const char *w, size_t wlen) {
    static const char *const k_c[] = {
        "auto", "break", "case", "char", "const", "continue", "default", "do",
        "double", "else", "enum", "extern", "float", "for", "goto", "if",
        "inline", "int", "long", "register", "restrict", "return", "short",
        "signed", "sizeof", "static", "struct", "switch", "typedef", "union",
        "unsigned", "void", "volatile", "while", "bool", "true", "false", "NULL",
        "class", "public", "private", "protected", "namespace", "template",
        "typename", "using", "new", "delete", "try", "catch", "throw", "let",
        "var", "function", "async", "await", "export", "import", "from", "fn",
        "pub", "impl", "trait", "match", "mut", "ref", "where", "func", "defer",
        "package", "type", "interface", "chan", "select", "nil", "null",
        "undefined", "size_t", "ssize_t", "pid_t", "off_t", "mode_t", "time_t",
        "int8_t", "int16_t", "int32_t", "int64_t", "uint8_t", "uint16_t",
        "uint32_t", "uint64_t", "FILE", "DIR", NULL
    };
    static const char *const k_py[] = {
        "and", "as", "assert", "async", "await", "break", "class", "continue",
        "def", "del", "elif", "else", "except", "False", "finally", "for",
        "from", "global", "if", "import", "in", "is", "lambda", "None",
        "nonlocal", "not", "or", "pass", "raise", "return", "True", "try",
        "while", "with", "yield", "self", "print", "end", "then", "elsif",
        "do", "module", "require", "sub", "my", "local", NULL
    };
    static const char *const k_sh[] = {
        "if", "then", "elif", "else", "fi", "for", "in", "do", "done",
        "while", "until", "loop", "case", "esac", "function", "fn", "end", "return",
        "exit", "export", "set", "unset", "local", "readonly", "declare",
        "alias", "unalias", "source", "echo", "printf", "read", "eval",
        "exec", "true", "false", "test", "bind", "has", "exists", NULL
    };
    static const char *const k_json[] = { "true", "false", "null", NULL };
    const char *const *list = k_c;
    if (lang == ES_HL_PY) list = k_py;
    else if (lang == ES_HL_SH) list = k_sh;
    else if (lang == ES_HL_JSON) list = k_json;
    for (int i = 0; list[i]; i++) {
        if (strlen(list[i]) == wlen && strncmp(list[i], w, wlen) == 0) {
            return 1;
        }
    }
    if (lang == ES_HL_AUTO) {
        for (int i = 0; k_py[i]; i++) {
            if (strlen(k_py[i]) == wlen && strncmp(k_py[i], w, wlen) == 0) return 1;
        }
        for (int i = 0; k_sh[i]; i++) {
            if (strlen(k_sh[i]) == wlen && strncmp(k_sh[i], w, wlen) == 0) return 1;
        }
    }
    return 0;
}

static int es_hl_has_ansi(const char *s) {
    return strstr(s, "\x1b[") != NULL;
}

static void es_hl_buf_put(es_pbuf *b, const char *s) {
    if (s && *s) es_pbuf_push(b, s, strlen(s));
}

static void es_hl_format_line(es_pbuf *out, const char *line, size_t len, int lang, int *in_block_comment, const char *search_q) {
    if (!line) return;
    size_t slen = search_q ? strlen(search_q) : 0;
    if (es_hl_has_ansi(line) && slen == 0) {
        es_pbuf_push(out, line, len);
        return;
    }
    if (es_hl_has_ansi(line) && slen > 0) {
        es_pbuf_push(out, line, len);
        return;
    }

    int use_hl = (lang != ES_HL_TEXT);
    const char *c_comment = "\x1b[38;5;242m";
    const char *c_string = "\x1b[38;5;114m";
    const char *c_keyword = "\x1b[38;5;176m";
    const char *c_preproc = "\x1b[38;5;80m";
    const char *c_num = "\x1b[38;5;215m";
    const char *c_func = "\x1b[38;5;111m";
    const char *c_key = "\x1b[38;5;110m";
    const char *c_head = "\x1b[1;38;5;81m";
    const char *c_match = "\x1b[48;5;220;38;5;16m";
    const char *c_rst = "\x1b[0m";

    size_t i = 0;
    int trimmed_md = 0;
    if (use_hl && lang == ES_HL_MD) {
        size_t k = 0;
        while (k < len && (line[k] == ' ' || line[k] == '\t')) k++;
        if (k < len && line[k] == '#') {
            trimmed_md = 1;
            es_hl_buf_put(out, c_head);
        }
    }

    while (i < len) {
        if (slen > 0 && i + slen <= len && es_smart_prefix(line + i, search_q, slen)) {
            es_hl_buf_put(out, c_match);
            es_pbuf_push(out, line + i, slen);
            es_hl_buf_put(out, c_rst);
            if (trimmed_md) es_hl_buf_put(out, c_head);
            i += slen;
            continue;
        }
        if (!use_hl) {
            es_pbuf_push(out, line + i, 1);
            i++;
            continue;
        }
        if (trimmed_md) {
            es_pbuf_push(out, line + i, 1);
            i++;
            continue;
        }
        if (in_block_comment && *in_block_comment) {
            es_hl_buf_put(out, c_comment);
            while (i < len) {
                if (slen > 0 && i + slen <= len && es_smart_prefix(line + i, search_q, slen)) {
                    es_hl_buf_put(out, c_match);
                    es_pbuf_push(out, line + i, slen);
                    es_hl_buf_put(out, c_rst);
                    es_hl_buf_put(out, c_comment);
                    i += slen;
                    continue;
                }
                if (line[i] == '*' && i + 1 < len && line[i + 1] == '/') {
                    es_pbuf_push(out, "*/", 2);
                    i += 2;
                    *in_block_comment = 0;
                    break;
                }
                es_pbuf_push(out, line + i, 1);
                i++;
            }
            es_hl_buf_put(out, c_rst);
            continue;
        }
        if (line[i] == '\t') {
            es_pbuf_push(out, "    ", 4);
            i++;
            continue;
        }
        if ((lang == ES_HL_C || lang == ES_HL_JSON || lang == ES_HL_AUTO) &&
            line[i] == '/' && i + 1 < len && line[i + 1] == '*') {
            if (in_block_comment) *in_block_comment = 1;
            es_hl_buf_put(out, c_comment);
            es_pbuf_push(out, "/*", 2);
            i += 2;
            while (i < len) {
                if (slen > 0 && i + slen <= len && es_smart_prefix(line + i, search_q, slen)) {
                    es_hl_buf_put(out, c_match);
                    es_pbuf_push(out, line + i, slen);
                    es_hl_buf_put(out, c_rst);
                    es_hl_buf_put(out, c_comment);
                    i += slen;
                    continue;
                }
                if (line[i] == '*' && i + 1 < len && line[i + 1] == '/') {
                    es_pbuf_push(out, "*/", 2);
                    i += 2;
                    if (in_block_comment) *in_block_comment = 0;
                    break;
                }
                es_pbuf_push(out, line + i, 1);
                i++;
            }
            es_hl_buf_put(out, c_rst);
            continue;
        }
        if ((lang == ES_HL_C || lang == ES_HL_JSON || lang == ES_HL_AUTO) &&
            line[i] == '/' && i + 1 < len && line[i + 1] == '/') {
            es_hl_buf_put(out, c_comment);
            while (i < len) {
                if (slen > 0 && i + slen <= len && es_smart_prefix(line + i, search_q, slen)) {
                    es_hl_buf_put(out, c_match);
                    es_pbuf_push(out, line + i, slen);
                    es_hl_buf_put(out, c_rst);
                    es_hl_buf_put(out, c_comment);
                    i += slen;
                    continue;
                }
                es_pbuf_push(out, line + i, 1);
                i++;
            }
            es_hl_buf_put(out, c_rst);
            continue;
        }
        if (line[i] == '#' && (lang == ES_HL_PY || lang == ES_HL_SH || lang == ES_HL_AUTO)) {
            int is_preproc = 0;
            size_t j = 0;
            while (j < i && (line[j] == ' ' || line[j] == '\t')) j++;
            if (j == i && lang == ES_HL_AUTO && i + 1 < len && isalpha((unsigned char)line[i + 1])) {
                if (strncmp(line + i + 1, "include", 7) == 0 ||
                    strncmp(line + i + 1, "define", 6) == 0 ||
                    strncmp(line + i + 1, "ifdef", 5) == 0 ||
                    strncmp(line + i + 1, "ifndef", 6) == 0 ||
                    strncmp(line + i + 1, "endif", 5) == 0 ||
                    strncmp(line + i + 1, "if", 2) == 0 ||
                    strncmp(line + i + 1, "else", 4) == 0 ||
                    strncmp(line + i + 1, "pragma", 6) == 0) {
                    is_preproc = 1;
                }
            }
            if (!is_preproc) {
                es_hl_buf_put(out, c_comment);
                while (i < len) {
                    if (slen > 0 && i + slen <= len && es_smart_prefix(line + i, search_q, slen)) {
                        es_hl_buf_put(out, c_match);
                        es_pbuf_push(out, line + i, slen);
                        es_hl_buf_put(out, c_rst);
                        es_hl_buf_put(out, c_comment);
                        i += slen;
                        continue;
                    }
                    es_pbuf_push(out, line + i, 1);
                    i++;
                }
                es_hl_buf_put(out, c_rst);
                continue;
            }
        }
        if (line[i] == '#' && (lang == ES_HL_C || lang == ES_HL_AUTO)) {
            size_t j = 0;
            while (j < i && (line[j] == ' ' || line[j] == '\t')) j++;
            if (j == i) {
                es_hl_buf_put(out, c_preproc);
                es_pbuf_push(out, &line[i], 1);
                i++;
                while (i < len && (isalpha((unsigned char)line[i]) || line[i] == '_')) {
                    es_pbuf_push(out, &line[i], 1);
                    i++;
                }
                es_hl_buf_put(out, c_rst);
                continue;
            }
        }
        if (line[i] == '"' || line[i] == '\'' || (lang == ES_HL_MD && line[i] == '`')) {
            char q = line[i];
            size_t end = i + 1;
            while (end < len) {
                if (line[end] == '\\' && q != '\'' && end + 1 < len) {
                    end += 2;
                    continue;
                }
                if (line[end] == q) {
                    end++;
                    break;
                }
                end++;
            }
            const char *scol = c_string;
            if ((lang == ES_HL_JSON || lang == ES_HL_AUTO) && q == '"') {
                size_t k = end;
                while (k < len && (line[k] == ' ' || line[k] == '\t')) k++;
                if (k < len && line[k] == ':') scol = c_key;
            } else if (lang == ES_HL_MD && q == '`') {
                scol = c_num;
            }
            es_hl_buf_put(out, scol);
            while (i < end) {
                if (slen > 0 && i + slen <= end && es_smart_prefix(line + i, search_q, slen)) {
                    es_hl_buf_put(out, c_match);
                    es_pbuf_push(out, line + i, slen);
                    es_hl_buf_put(out, c_rst);
                    es_hl_buf_put(out, scol);
                    i += slen;
                    continue;
                }
                es_pbuf_push(out, line + i, 1);
                i++;
            }
            es_hl_buf_put(out, c_rst);
            continue;
        }
        if (isdigit((unsigned char)line[i]) &&
            (i == 0 || (!isalnum((unsigned char)line[i - 1]) && line[i - 1] != '_'))) {
            es_hl_buf_put(out, c_num);
            while (i < len && (isxdigit((unsigned char)line[i]) || line[i] == '.' || line[i] == 'x' || line[i] == 'X' || line[i] == '_')) {
                es_pbuf_push(out, line + i, 1);
                i++;
            }
            es_hl_buf_put(out, c_rst);
            continue;
        }
        if (isalpha((unsigned char)line[i]) || line[i] == '_') {
            size_t st = i;
            while (i < len && (isalnum((unsigned char)line[i]) || line[i] == '_')) i++;
            size_t wlen = i - st;
            if (lang != ES_HL_MD && es_hl_is_kw(lang, line + st, wlen)) {
                es_hl_buf_put(out, c_keyword);
                es_pbuf_push(out, line + st, wlen);
                es_hl_buf_put(out, c_rst);
            } else if (i < len && line[i] == '(' && lang != ES_HL_JSON && lang != ES_HL_MD) {
                es_hl_buf_put(out, c_func);
                es_pbuf_push(out, line + st, wlen);
                es_hl_buf_put(out, c_rst);
            } else {
                es_pbuf_push(out, line + st, wlen);
            }
            continue;
        }
        es_pbuf_push(out, line + i, 1);
        i++;
    }
    if (trimmed_md) {
        es_hl_buf_put(out, c_rst);
    }
}

typedef struct {
    char **lines;
    size_t count;
    size_t cap;
} es_lines;

static void es_lines_push(es_lines *ls, const char *s, size_t n) {
    if (ls->count >= ls->cap) {
        size_t ncap = ls->cap ? ls->cap * 2 : 128;
        char **nl = realloc(ls->lines, ncap * sizeof(char *));
        if (!nl) return;
        ls->lines = nl;
        ls->cap = ncap;
    }
    char *cp = malloc(n + 1);
    if (!cp) return;
    if (n > 0) memcpy(cp, s, n);
    cp[n] = '\0';
    ls->lines[ls->count++] = cp;
}

static void es_lines_free(es_lines *ls) {
    for (size_t i = 0; i < ls->count; i++) {
        free(ls->lines[i]);
    }
    free(ls->lines);
    ls->lines = NULL;
    ls->count = 0;
    ls->cap = 0;
}

static int es_read_stream_lines(FILE *fp, es_lines *ls) {
    char *line = NULL;
    size_t cap = 0;
    ssize_t n;
    while ((n = getline(&line, &cap, fp)) >= 0) {
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) {
            n--;
        }
        es_lines_push(ls, line, (size_t)n);
    }
    free(line);
    return 0;
}

static int es_count_digits(size_t n) {
    int d = 1;
    while (n >= 10) {
        n /= 10;
        d++;
    }
    return d;
}

#define ES_SGR_BUF_SZ 96

static void es_sgr_update(char *active, size_t active_sz, const char *seq, size_t seq_len) {
    if (!active || active_sz == 0 || seq_len == 0) return;
    if ((seq_len == 3 && memcmp(seq, "\x1b[m", 3) == 0) ||
        (seq_len == 4 && memcmp(seq, "\x1b[0m", 4) == 0)) {
        active[0] = '\0';
        return;
    }
    size_t cur = strlen(active);
    if (cur + seq_len + 1 < active_sz) {
        memcpy(active + cur, seq, seq_len);
        active[cur + seq_len] = '\0';
    } else if (seq_len + 1 < active_sz) {
        memcpy(active, seq, seq_len);
        active[seq_len] = '\0';
    }
}

static int es_is_wrap_ws(unsigned int cp) {
    return cp == ' ' || cp == '\t';
}

static void es_ansi_wrap_chunk(
    const char *s,
    size_t len,
    size_t start,
    int max_cols,
    const char *init_sgr,
    size_t *out_end,
    size_t *out_next,
    char *out_next_sgr,
    size_t next_sgr_sz
) {
    if (max_cols < 1) max_cols = 1;
    char sgr[ES_SGR_BUF_SZ];
    snprintf(sgr, sizeof(sgr), "%s", init_sgr ? init_sgr : "");

    size_t i = start;
    int col = 0;
    int seen_non_ws = 0;
    int in_ws = 0;

    size_t last_bp_end = start;
    size_t last_bp_next = start;
    int has_bp = 0;
    char last_bp_sgr[ES_SGR_BUF_SZ];
    last_bp_sgr[0] = '\0';

    while (i < len) {
        unsigned char c = (unsigned char)s[i];
        if (c == ES_KEY_ESC && i + 1 < len && s[i + 1] == '[') {
            size_t j = i + 2;
            while (j < len && !isalpha((unsigned char)s[j]) && s[j] != 'm') {
                j++;
            }
            if (j < len) {
                char final_ch = s[j];
                j++;
                if (final_ch == 'm') {
                    es_sgr_update(sgr, sizeof(sgr), s + i, j - i);
                    if (in_ws && has_bp && last_bp_next == i) {
                        last_bp_next = j;
                        snprintf(last_bp_sgr, sizeof(last_bp_sgr), "%s", sgr);
                    }
                }
            }
            i = j;
            continue;
        }

        size_t step = 0;
        unsigned int cp = es_utf8_cp_at(s + i, len - i, &step);
        if (step == 0) break;
        int w = (cp == '\t') ? (4 - (col % 4)) : es_cp_width(cp);
        if (w < 0) w = 0;

        if (col > 0 && col + w > max_cols) {
            if (es_is_wrap_ws(cp)) {
                size_t end = in_ws ? last_bp_end : i;
                size_t nxt = i;
                char nsgr[ES_SGR_BUF_SZ];
                snprintf(nsgr, sizeof(nsgr), "%s", sgr);
                while (nxt < len) {
                    unsigned char nc = (unsigned char)s[nxt];
                    if (nc == ES_KEY_ESC && nxt + 1 < len && s[nxt + 1] == '[') {
                        size_t j = nxt + 2;
                        while (j < len && !isalpha((unsigned char)s[j]) && s[j] != 'm') j++;
                        if (j < len) {
                            char final_ch = s[j++];
                            if (final_ch == 'm') {
                                es_sgr_update(nsgr, sizeof(nsgr), s + nxt, j - nxt);
                            }
                        }
                        nxt = j;
                        continue;
                    }
                    size_t nstep = 0;
                    unsigned int ncp = es_utf8_cp_at(s + nxt, len - nxt, &nstep);
                    if (nstep == 0 || !es_is_wrap_ws(ncp)) break;
                    nxt += nstep;
                }
                *out_end = end;
                *out_next = nxt;
                if (out_next_sgr && next_sgr_sz > 0) {
                    snprintf(out_next_sgr, next_sgr_sz, "%s", nsgr);
                }
                return;
            }
            if (has_bp && last_bp_end > start) {
                *out_end = last_bp_end;
                *out_next = last_bp_next;
                if (out_next_sgr && next_sgr_sz > 0) {
                    snprintf(out_next_sgr, next_sgr_sz, "%s", last_bp_sgr);
                }
                return;
            }
            *out_end = i;
            *out_next = i;
            if (out_next_sgr && next_sgr_sz > 0) {
                snprintf(out_next_sgr, next_sgr_sz, "%s", sgr);
            }
            return;
        }

        if (es_is_wrap_ws(cp)) {
            if (seen_non_ws) {
                if (!in_ws) {
                    last_bp_end = i;
                    in_ws = 1;
                }
                last_bp_next = i + step;
                snprintf(last_bp_sgr, sizeof(last_bp_sgr), "%s", sgr);
                has_bp = 1;
            }
        } else {
            seen_non_ws = 1;
            in_ws = 0;
        }

        col += w;
        i += step;
    }

    *out_end = len;
    *out_next = len;
    if (out_next_sgr && next_sgr_sz > 0) {
        snprintf(out_next_sgr, next_sgr_sz, "%s", sgr);
    }
}

static void es_print_wrapped_open(const char *s, size_t len, int nw, size_t line_no, int use_color, int wrap_cols) {
    int gutter_w = nw + 3;
    if (wrap_cols <= gutter_w) {
        if (use_color) {
            printf("\x1b[38;5;240m%*zu │\x1b[0m %.*s\x1b[0m\n", nw, line_no, (int)len, s);
        } else {
            printf("%*zu | %.*s\n", nw, line_no, (int)len, s);
        }
        return;
    }

    int text_w = wrap_cols - gutter_w;
    size_t pos = 0;
    int is_cont = 0;
    char active_sgr[ES_SGR_BUF_SZ];
    active_sgr[0] = '\0';

    do {
        size_t chunk_end = len;
        size_t next_pos = len;
        char next_sgr[ES_SGR_BUF_SZ];
        next_sgr[0] = '\0';

        es_ansi_wrap_chunk(s, len, pos, text_w, active_sgr, &chunk_end, &next_pos, next_sgr, sizeof(next_sgr));

        if (!is_cont) {
            if (use_color) {
                printf("\x1b[38;5;240m%*zu │\x1b[0m ", nw, line_no);
            } else {
                printf("%*zu | ", nw, line_no);
            }
        } else {
            if (use_color) {
                printf("\x1b[38;5;240m%*s │\x1b[0m ", nw, "");
            } else {
                printf("%*s | ", nw, "");
            }
        }

        if (use_color && active_sgr[0]) {
            fputs(active_sgr, stdout);
        }
        if (chunk_end > pos) {
            fwrite(s + pos, 1, chunk_end - pos, stdout);
        }
        if (use_color) {
            fputs("\x1b[0m\n", stdout);
        } else {
            putchar('\n');
        }

        snprintf(active_sgr, sizeof(active_sgr), "%s", next_sgr);
        if (next_pos <= pos && pos < len) {
            size_t step = 0;
            es_utf8_cp_at(s + pos, len - pos, &step);
            pos += (step > 0 ? step : 1);
        } else {
            pos = next_pos;
        }
        is_cont = 1;
    } while (pos < len);
}

static int bi_open(int argc, char **argv) {
    int is_tty = isatty(STDOUT_FILENO);
    int use_color = is_tty;
    int force_color = 0;
    int wrap_cols = is_tty ? es_tty_cols(STDOUT_FILENO) : 0;
    int files_start = 1;
    while (files_start < argc && argv[files_start][0] == '-' && argv[files_start][1] != '\0') {
        if (strcmp(argv[files_start], "-h") == 0 || strcmp(argv[files_start], "--help") == 0) {
            printf("usage: open [options] [file...]\n\n");
            printf("  --color                   Force syntax highlighting\n");
            printf("  --no-color                Disable syntax highlighting\n");
            printf("  -h, --help                Show this help\n");
            return ES_EXIT_OK;
        }
        if (strcmp(argv[files_start], "--") == 0) {
            files_start++;
            break;
        }
        break;
    }
    if (files_start < argc && strcmp(argv[files_start], "--no-color") == 0) {
        use_color = 0;
        files_start++;
    } else if (files_start < argc && strcmp(argv[files_start], "--color") == 0) {
        use_color = 1;
        force_color = 1;
        files_start++;
    }
    int show_gutter = is_tty || force_color;
    int nfiles = argc - files_start;
    if (!show_gutter) {
        char buf[65536];
        if (nfiles <= 0) {
            size_t r;
            while ((r = fread(buf, 1, sizeof(buf), stdin)) > 0) {
                if (fwrite(buf, 1, r, stdout) != r) break;
            }
            fflush(stdout);
            return ES_EXIT_OK;
        }
        int rc = ES_EXIT_OK;
        for (int f = files_start; f < argc; f++) {
            FILE *fp = fopen(argv[f], "r");
            if (!fp) {
                fprintf(stderr, "open: %s: %s\n", argv[f], strerror(errno));
                rc = ES_EXIT_FAIL;
                continue;
            }
            setvbuf(fp, NULL, _IOFBF, 65536);
            size_t r;
            while ((r = fread(buf, 1, sizeof(buf), fp)) > 0) {
                if (fwrite(buf, 1, r, stdout) != r) break;
            }
            fclose(fp);
        }
        fflush(stdout);
        return rc;
    }
    if (nfiles <= 0) {
        es_lines ls = { NULL, 0, 0 };
        es_read_stream_lines(stdin, &ls);
        int nw = es_count_digits(ls.count);
        if (nw < 3) nw = 3;
        int bc = 0;
        es_pbuf pb = { NULL, 0, 0 };
        for (size_t i = 0; i < ls.count; i++) {
            size_t slen = strlen(ls.lines[i]);
            if (use_color) {
                pb.len = 0;
                if (pb.buf) pb.buf[0] = '\0';
                es_hl_format_line(&pb, ls.lines[i], slen, ES_HL_AUTO, &bc, NULL);
                es_print_wrapped_open(pb.buf ? pb.buf : "", pb.len, nw, i + 1, 1, wrap_cols);
            } else {
                es_print_wrapped_open(ls.lines[i], slen, nw, i + 1, 0, wrap_cols);
            }
        }
        free(pb.buf);
        es_lines_free(&ls);
        fflush(stdout);
        return ES_EXIT_OK;
    }
    int rc = ES_EXIT_OK;
    es_pbuf pb = { NULL, 0, 0 };
    for (int f = files_start; f < argc; f++) {
        FILE *fp = fopen(argv[f], "r");
        if (!fp) {
            fprintf(stderr, "open: %s: %s\n", argv[f], strerror(errno));
            rc = ES_EXIT_FAIL;
            continue;
        }
        setvbuf(fp, NULL, _IOFBF, 65536);
        es_lines ls = { NULL, 0, 0 };
        es_read_stream_lines(fp, &ls);
        fclose(fp);
        if (nfiles > 1) {
            if (use_color) {
                printf("\x1b[38;5;242m─── %s ───\x1b[0m\n", argv[f]);
            } else {
                printf("--- %s ---\n", argv[f]);
            }
        }
        int nw = es_count_digits(ls.count);
        if (nw < 3) nw = 3;
        int lang = es_hl_detect_lang(argv[f]);
        int bc = 0;
        for (size_t i = 0; i < ls.count; i++) {
            size_t slen = strlen(ls.lines[i]);
            if (use_color) {
                pb.len = 0;
                if (pb.buf) pb.buf[0] = '\0';
                es_hl_format_line(&pb, ls.lines[i], slen, lang, &bc, NULL);
                es_print_wrapped_open(pb.buf ? pb.buf : "", pb.len, nw, i + 1, 1, wrap_cols);
            } else {
                es_print_wrapped_open(ls.lines[i], slen, nw, i + 1, 0, wrap_cols);
            }
        }
        es_lines_free(&ls);
    }
    free(pb.buf);
    fflush(stdout);
    return rc;
}

static int es_read_key_fd(int fd, int prev_cols, int prev_rows) {
    unsigned char c = 0;
    while (1) {
        if (g_winch || es_tty_cols(fd) != prev_cols || es_tty_rows(fd) != prev_rows) {
            g_winch = 0;
            return -2;
        }
        struct pollfd rp;
        rp.fd = fd;
        rp.events = POLLIN;
        int pr = poll(&rp, 1, 100);
        if (pr == 0) {
            continue;
        }
        if (pr < 0) {
            if (errno == EINTR) {
                if (g_winch || es_tty_cols(fd) != prev_cols || es_tty_rows(fd) != prev_rows) {
                    g_winch = 0;
                    return -2;
                }
                continue;
            }
            return -1;
        }
        ssize_t r = read(fd, &c, 1);
        if (r == 1) break;
        if (r == 0) return -1;
        if (errno == EINTR) {
            if (g_winch) {
                g_winch = 0;
                return -2;
            }
            continue;
        }
        return -1;
    }
    if (c != ES_KEY_ESC) {
        return c;
    }
    struct pollfd pfd;
    pfd.fd = fd;
    pfd.events = POLLIN;
    if (poll(&pfd, 1, 50) <= 0) {
        return ES_KEY_ESC;
    }
    unsigned char seq[16];
    if (read(fd, &seq[0], 1) != 1) return ES_KEY_ESC;
    if (seq[0] == '[') {
        size_t n = 0;
        while (n + 1 < sizeof(seq)) {
            if (poll(&pfd, 1, 50) <= 0) return ES_KEY_ESC;
            if (read(fd, &seq[n], 1) != 1) return ES_KEY_ESC;
            char ch = (char)seq[n++];
            if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '~') break;
        }
        seq[n] = '\0';
        if (n == 1) {
            if (seq[0] == 'A') return ES_KEY_ARROW_UP;
            if (seq[0] == 'B') return ES_KEY_ARROW_DOWN;
            if (seq[0] == 'C') return ES_KEY_ARROW_RIGHT;
            if (seq[0] == 'D') return ES_KEY_ARROW_LEFT;
            if (seq[0] == 'H') return ES_KEY_HOME;
            if (seq[0] == 'F') return ES_KEY_END;
        } else if (strcmp((char *)seq, "5~") == 0) {
            return 2050;
        } else if (strcmp((char *)seq, "6~") == 0) {
            return 2051;
        } else if (strcmp((char *)seq, "1~") == 0 || strcmp((char *)seq, "7~") == 0) {
            return ES_KEY_HOME;
        } else if (strcmp((char *)seq, "4~") == 0 || strcmp((char *)seq, "8~") == 0) {
            return ES_KEY_END;
        }
    }
    return ES_KEY_ESC;
}

static int es_find_match_idx(const es_lines *ls, const char *q, size_t from, int dir) {
    if (!q || !*q || ls->count == 0) return -1;
    if (dir >= 0) {
        for (size_t i = from; i < ls->count; i++) {
            if (ci_contains(ls->lines[i], q)) return (int)i;
        }
        for (size_t i = 0; i < from && i < ls->count; i++) {
            if (ci_contains(ls->lines[i], q)) return (int)i;
        }
    } else {
        for (size_t i = from + 1; i > 0; i--) {
            if (ci_contains(ls->lines[i - 1], q)) return (int)(i - 1);
        }
        for (size_t i = ls->count; i > from + 1; i--) {
            if (ci_contains(ls->lines[i - 1], q)) return (int)(i - 1);
        }
    }
    return -1;
}

typedef struct {
    size_t line_idx;
    size_t start_off;
    size_t end_off;
    int is_cont;
    char sgr[ES_SGR_BUF_SZ];
} es_vrow;

typedef struct {
    es_vrow *items;
    size_t count;
    size_t cap;
} es_vrows;

static void es_vrows_push(es_vrows *vr, size_t line_idx, size_t start_off, size_t end_off, int is_cont, const char *sgr) {
    if (vr->count >= vr->cap) {
        size_t ncap = vr->cap ? vr->cap * 2 : 256;
        es_vrow *ni = realloc(vr->items, ncap * sizeof(es_vrow));
        if (!ni) return;
        vr->items = ni;
        vr->cap = ncap;
    }
    es_vrow *it = &vr->items[vr->count++];
    it->line_idx = line_idx;
    it->start_off = start_off;
    it->end_off = end_off;
    it->is_cont = is_cont;
    snprintf(it->sgr, sizeof(it->sgr), "%s", sgr ? sgr : "");
}

static void es_build_vrows(
    es_vrows *vr,
    const es_lines *ls,
    const int *block_states,
    int lang,
    const char *search_q,
    int text_w,
    es_pbuf *tmp_hl
) {
    vr->count = 0;
    if (vr->cap < ls->count && ls->count > 0) {
        es_vrow *ni = realloc(vr->items, ls->count * sizeof(es_vrow));
        if (ni) {
            vr->items = ni;
            vr->cap = ls->count;
        }
    }
    if (text_w < 1) text_w = 1;
    const char *sq = (search_q && search_q[0]) ? search_q : NULL;
    for (size_t i = 0; i < ls->count; i++) {
        tmp_hl->len = 0;
        if (tmp_hl->buf) tmp_hl->buf[0] = '\0';
        int bc = block_states ? block_states[i] : 0;
        es_hl_format_line(tmp_hl, ls->lines[i], strlen(ls->lines[i]), lang, &bc, sq);
        const char *hstr = tmp_hl->buf ? tmp_hl->buf : "";
        size_t hlen = tmp_hl->len;

        size_t pos = 0;
        int is_cont = 0;
        char active_sgr[ES_SGR_BUF_SZ];
        active_sgr[0] = '\0';
        do {
            size_t chunk_end = hlen;
            size_t next_pos = hlen;
            char next_sgr[ES_SGR_BUF_SZ];
            next_sgr[0] = '\0';
            es_ansi_wrap_chunk(hstr, hlen, pos, text_w, active_sgr, &chunk_end, &next_pos, next_sgr, sizeof(next_sgr));
            es_vrows_push(vr, i, pos, chunk_end, is_cont, active_sgr);
            {
                size_t sl = strlen(next_sgr);
                if (sl >= sizeof(active_sgr)) sl = sizeof(active_sgr) - 1;
                memcpy(active_sgr, next_sgr, sl);
                active_sgr[sl] = '\0';
            }
            if (next_pos <= pos && pos < hlen) {
                size_t step = 0;
                es_utf8_cp_at(hstr + pos, hlen - pos, &step);
                pos += (step > 0 ? step : 1);
            } else {
                pos = next_pos;
            }
            is_cont = 1;
        } while (pos < hlen);
    }
}

static size_t es_vrow_for_line(const es_vrows *vr, size_t line_idx) {
    if (vr->count == 0) return 0;
    size_t lo = 0, hi = vr->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (vr->items[mid].line_idx < line_idx) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo < vr->count ? lo : vr->count - 1;
}

static int es_line_has_num_prefix(const char *s, size_t len) {
    size_t i = 0;
    while (i < len) {
        if (s[i] == ES_KEY_ESC && i + 1 < len && s[i + 1] == '[') {
            i += 2;
            while (i < len && !isalpha((unsigned char)s[i]) && s[i] != 'm') i++;
            if (i < len) i++;
            continue;
        }
        if (s[i] == ' ') {
            i++;
            continue;
        }
        break;
    }
    size_t dstart = i;
    while (i < len && isdigit((unsigned char)s[i])) i++;
    if (i > dstart) {
        if (i < len && s[i] == ':') return 1;
        if (i + 3 <= len && memcmp(s + i, " | ", 3) == 0) return 1;
        if (i + 5 <= len && memcmp(s + i, " │ ", 5) == 0) return 1;
        if (i + 4 <= len && memcmp(s + i, " │", 4) == 0) return 1;
    }
    i = dstart;
    while (i < len && s[i] != ':' && s[i] != ' ' && s[i] != '\t') i++;
    if (i > dstart && i < len && s[i] == ':') {
        i++;
        size_t nd = i;
        while (i < len && isdigit((unsigned char)s[i])) i++;
        if (i > nd && i < len && s[i] == ':') return 1;
    }
    return 0;
}

static int bi_get(int argc, char **argv) {
    if (argc >= 2 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0)) {
        printf("usage: get [file]\n\n");
        printf("  Reads piped input or a file and opens it in a highlighted pager\n");
        printf("  -h, --help                Show this help\n");
        return ES_EXIT_OK;
    }
    es_lines ls = { NULL, 0, 0 };
    const char *label = "stdin";
    int lang = ES_HL_AUTO;
    if (argc >= 2 && strcmp(argv[1], "-") != 0) {
        FILE *fp = fopen(argv[1], "r");
        if (!fp) {
            fprintf(stderr, "get: %s: %s\n", argv[1], strerror(errno));
            return ES_EXIT_FAIL;
        }
        setvbuf(fp, NULL, _IOFBF, 65536);
        label = argv[1];
        lang = es_hl_detect_lang(argv[1]);
        es_read_stream_lines(fp, &ls);
        fclose(fp);
    } else {
        es_read_stream_lines(stdin, &ls);
    }

    int tty_fd = open("/dev/tty", O_RDWR);
    if (tty_fd < 0) {
        for (size_t i = 0; i < ls.count; i++) {
            puts(ls.lines[i]);
        }
        fflush(stdout);
        es_lines_free(&ls);
        return ES_EXIT_OK;
    }

    struct termios old_t, raw_t;
    if (tcgetattr(tty_fd, &old_t) != 0) {
        close(tty_fd);
        for (size_t i = 0; i < ls.count; i++) {
            puts(ls.lines[i]);
        }
        fflush(stdout);
        es_lines_free(&ls);
        return ES_EXIT_OK;
    }
    raw_t = old_t;
    raw_t.c_iflag &= ~(unsigned)(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw_t.c_oflag |= (unsigned)(OPOST | ONLCR);
    raw_t.c_cflag |= (unsigned)(CS8);
    raw_t.c_lflag &= ~(unsigned)(ECHO | ICANON | IEXTEN | ISIG);
    raw_t.c_cc[VMIN] = 1;
    raw_t.c_cc[VTIME] = 0;
    tcsetattr(tty_fd, TCSADRAIN, &raw_t);

    int *block_states = calloc(ls.count + 1, sizeof(int));
    if (block_states && (lang == ES_HL_C || lang == ES_HL_AUTO)) {
        int bc = 0;
        for (size_t i = 0; i < ls.count; i++) {
            block_states[i] = bc;
            const char *s = ls.lines[i];
            size_t sl = strlen(s);
            int in_sq = 0, in_dq = 0;
            for (size_t k = 0; k < sl; k++) {
                if (bc) {
                    if (s[k] == '*' && k + 1 < sl && s[k + 1] == '/') {
                        bc = 0;
                        k++;
                    }
                    continue;
                }
                if (s[k] == '\\' && (in_sq || in_dq) && k + 1 < sl) { k++; continue; }
                if (s[k] == '\'' && !in_dq) { in_sq = !in_sq; continue; }
                if (s[k] == '"' && !in_sq) { in_dq = !in_dq; continue; }
                if (!in_sq && !in_dq) {
                    if (s[k] == '/' && k + 1 < sl && s[k + 1] == '/') break;
                    if (s[k] == '/' && k + 1 < sl && s[k + 1] == '*') {
                        bc = 1;
                        k++;
                    }
                }
            }
        }
    }

    const char *enter_seq = "\x1b[?1049h\x1b[?25l";
    es_write_all(tty_fd, enter_seq, strlen(enter_seq));

    size_t top = 0;
    int mode = 0;
    int search_dir = 1;
    int search_dirty = 1;
    char search_q[ES_MAX_SUGGEST] = "";
    char input_buf[ES_MAX_SUGGEST] = "";
    size_t input_len = 0;
    int count_acc = 0;
    int pending_g = 0;
    int pending_Z = 0;
    int show_gutter = 1;
    if (argc < 2 || strcmp(argv[1], "-") == 0) {
        for (size_t i = 0; i < ls.count; i++) {
            if (ls.lines[i][0] != '\0') {
                if (es_line_has_num_prefix(ls.lines[i], strlen(ls.lines[i]))) {
                    show_gutter = 0;
                }
                break;
            }
        }
    }
    int nw = es_count_digits(ls.count);
    if (nw < 3) nw = 3;
    if (nw > 20) nw = 20;

    es_pbuf frame = { NULL, 0, 0 };
    es_pbuf hl = { NULL, 0, 0 };
    es_vrows vrows = { NULL, 0, 0 };
    int last_cols = 0;
    int last_rows = 0;
    int last_wrap_w = 0;
    g_winch = 0;

    while (1) {
        int cols = es_tty_cols(tty_fd);
        int rows = es_tty_rows(tty_fd);
        if (cols < 16) cols = 16;
        if (rows < 3) rows = 3;
        int resized = (cols != last_cols || rows != last_rows);
        int gutter_w = show_gutter ? (nw + 3) : 0;
        int text_w = cols > gutter_w ? cols - gutter_w : 1;

        if (text_w != last_wrap_w || search_dirty) {
            size_t anchor_line = (vrows.count > 0 && top < vrows.count) ? vrows.items[top].line_idx : 0;
            es_build_vrows(&vrows, &ls, block_states, lang, search_q, text_w, &hl);
            last_wrap_w = text_w;
            search_dirty = 0;
            if (resized) {
                top = es_vrow_for_line(&vrows, anchor_line);
            }
        }

        last_cols = cols;
        last_rows = rows;
        int view_rows = rows - 1;
        size_t max_top = vrows.count > (size_t)view_rows ? vrows.count - (size_t)view_rows : 0;
        if (top > max_top) top = max_top;

        frame.len = 0;
        if (frame.buf) frame.buf[0] = '\0';
        if (resized) {
            es_hl_buf_put(&frame, "\x1b[?2026h\x1b[2J\x1b[H");
        } else {
            es_hl_buf_put(&frame, "\x1b[?2026h\x1b[H");
        }

        size_t cached_line = (size_t)-1;
        for (int r = 0; r < view_rows; r++) {
            size_t vidx = top + (size_t)r;
            if (vidx < vrows.count) {
                const es_vrow *vr = &vrows.items[vidx];
                if (show_gutter) {
                    char numbuf[64];
                    if (!vr->is_cont) {
                        snprintf(numbuf, sizeof(numbuf), "\x1b[38;5;240m%*zu │\x1b[0m ", nw, vr->line_idx + 1);
                    } else {
                        snprintf(numbuf, sizeof(numbuf), "\x1b[38;5;240m%*s │\x1b[0m ", nw, "");
                    }
                    es_hl_buf_put(&frame, numbuf);
                }

                if (vr->line_idx != cached_line) {
                    hl.len = 0;
                    if (hl.buf) hl.buf[0] = '\0';
                    int bc = block_states ? block_states[vr->line_idx] : 0;
                    es_hl_format_line(&hl, ls.lines[vr->line_idx], strlen(ls.lines[vr->line_idx]), lang, &bc, search_q[0] ? search_q : NULL);
                    cached_line = vr->line_idx;
                }
                const char *hstr = hl.buf ? hl.buf : "";
                if (vr->sgr[0]) {
                    es_hl_buf_put(&frame, vr->sgr);
                }
                if (vr->end_off > vr->start_off && vr->end_off <= hl.len) {
                    es_pbuf_push(&frame, hstr + vr->start_off, vr->end_off - vr->start_off);
                }
                es_hl_buf_put(&frame, "\x1b[0m\x1b[K");
            } else {
                es_hl_buf_put(&frame, "\x1b[38;5;238m~\x1b[0m\x1b[K");
            }
            if (r + 1 < rows) {
                es_hl_buf_put(&frame, "\r\n");
            }
        }

        char status_l[ES_MAX_PATH + 64];
        char status_r[64];
        if (mode == 1) {
            snprintf(status_l, sizeof(status_l), "/%s", input_buf);
            es_hl_buf_put(&frame, "\x1b[0m\x1b[K");
            es_hl_buf_put(&frame, status_l);
            es_hl_buf_put(&frame, "\x1b[?25h\x1b[?2026l");
        } else if (mode == 2) {
            snprintf(status_l, sizeof(status_l), "?%s", input_buf);
            es_hl_buf_put(&frame, "\x1b[0m\x1b[K");
            es_hl_buf_put(&frame, status_l);
            es_hl_buf_put(&frame, "\x1b[?25h\x1b[?2026l");
        } else if (mode == 3) {
            snprintf(status_l, sizeof(status_l), ":%s", input_buf);
            es_hl_buf_put(&frame, "\x1b[0m\x1b[K");
            es_hl_buf_put(&frame, status_l);
            es_hl_buf_put(&frame, "\x1b[?25h\x1b[?2026l");
        } else {
            size_t end_vidx = top + (size_t)view_rows;
            if (end_vidx > vrows.count) end_vidx = vrows.count;
            size_t end_line = (end_vidx > 0 && vrows.count > 0) ? (vrows.items[end_vidx - 1].line_idx + 1) : 0;
            if (end_line > ls.count) end_line = ls.count;
            int pct = ls.count > 0 ? (int)((end_line * 100) / ls.count) : 100;
            if (search_q[0]) {
                snprintf(status_l, sizeof(status_l), " %s  /%s", label, search_q);
            } else {
                snprintf(status_l, sizeof(status_l), " %s", label);
            }
            snprintf(status_r, sizeof(status_r), "%zu/%zu  %d%% ", end_line, ls.count, pct);
            int lw = visible_len(status_l);
            int rw = visible_len(status_r);
            es_hl_buf_put(&frame, "\x1b[48;5;236;38;5;252m");
            if (lw + rw <= cols) {
                int pad = cols - lw - rw;
                es_hl_buf_put(&frame, status_l);
                for (int p = 0; p < pad; p++) es_pbuf_push(&frame, " ", 1);
                es_hl_buf_put(&frame, status_r);
            } else if (rw <= cols) {
                int pad = cols - rw;
                for (int p = 0; p < pad; p++) es_pbuf_push(&frame, " ", 1);
                es_hl_buf_put(&frame, status_r);
            } else {
                size_t fit = es_utf8_fit_cols(status_r, strlen(status_r), cols, NULL);
                es_pbuf_push(&frame, status_r, fit);
            }
            es_hl_buf_put(&frame, "\x1b[K\x1b[0m\x1b[?25l\x1b[?2026l");
        }

        if (frame.buf && frame.len > 0) {
            es_write_all(tty_fd, frame.buf, frame.len);
        }

        int key = es_read_key_fd(tty_fd, cols, rows);
        if (key == -2) {
            continue;
        }
        if (key < 0) {
            break;
        }

        if (mode != 0) {
            if (key == ES_KEY_ESC || key == ES_KEY_CTRL_C) {
                mode = 0;
                input_buf[0] = '\0';
                input_len = 0;
            } else if (key == ES_KEY_ENTER_CR || key == ES_KEY_ENTER_LF) {
                if (mode == 1 || mode == 2) {
                    search_dir = (mode == 1) ? 1 : -1;
                    if (input_buf[0]) {
                        snprintf(search_q, sizeof(search_q), "%s", input_buf);
                        search_dirty = 1;
                    }
                    size_t cur_line = (vrows.count > 0 && top < vrows.count) ? vrows.items[top].line_idx : 0;
                    int m = es_find_match_idx(&ls, search_q, search_dir > 0 ? cur_line : (cur_line > 0 ? cur_line - 1 : 0), search_dir);
                    if (m >= 0) {
                        if (search_dirty) {
                            es_build_vrows(&vrows, &ls, block_states, lang, search_q, text_w, &hl);
                            last_wrap_w = text_w;
                            search_dirty = 0;
                            max_top = vrows.count > (size_t)view_rows ? vrows.count - (size_t)view_rows : 0;
                        }
                        top = es_vrow_for_line(&vrows, (size_t)m);
                        if (top > max_top) top = max_top;
                    }
                } else if (mode == 3) {
                    if (input_buf[0]) {
                        long target = atol(input_buf);
                        if (target <= 1) top = 0;
                        else {
                            size_t t = es_vrow_for_line(&vrows, (size_t)(target - 1));
                            top = t > max_top ? max_top : t;
                        }
                    }
                }
                mode = 0;
                input_buf[0] = '\0';
                input_len = 0;
            } else if (key == ES_KEY_BACKSPACE || key == ES_KEY_CTRL_H) {
                if (input_len > 0) {
                    input_len = es_utf8_prev(input_buf, input_len);
                    input_buf[input_len] = '\0';
                }
            } else if (key == ES_KEY_CTRL_U) {
                input_len = 0;
                input_buf[0] = '\0';
            } else if (key >= 32 && key < 256 && input_len + 1 < sizeof(input_buf)) {
                input_buf[input_len++] = (char)key;
                input_buf[input_len] = '\0';
            }
            continue;
        }

        if (pending_Z) {
            pending_Z = 0;
            if (key == 'Z' || key == 'Q') {
                break;
            }
        }
        if (pending_g) {
            pending_g = 0;
            if (key == 'g') {
                if (count_acc > 0) {
                    size_t t = es_vrow_for_line(&vrows, (size_t)(count_acc - 1));
                    top = t > max_top ? max_top : t;
                } else {
                    top = 0;
                }
                count_acc = 0;
                continue;
            }
        }

        if (key >= '0' && key <= '9') {
            if (key == '0' && count_acc == 0) {

            } else {
                count_acc = count_acc * 10 + (key - '0');
                if (count_acc > 1000000) count_acc = 1000000;
            }
            continue;
        }

        int step = count_acc > 0 ? count_acc : 1;
        int had_count = (count_acc > 0);
        count_acc = 0;

        if (key == 'q' || key == 'Q' || key == ES_KEY_CTRL_C) {
            break;
        } else if (key == 'Z') {
            pending_Z = 1;
        } else if (key == 'j' || key == ES_KEY_ARROW_DOWN || key == ES_KEY_CTRL_N || key == ES_KEY_ENTER_CR || key == ES_KEY_ENTER_LF) {
            top = (top + (size_t)step < max_top) ? (top + (size_t)step) : max_top;
        } else if (key == 'k' || key == ES_KEY_ARROW_UP || key == ES_KEY_CTRL_P) {
            top = (top > (size_t)step) ? (top - (size_t)step) : 0;
        } else if (key == 'g') {
            if (had_count) {
                size_t t = es_vrow_for_line(&vrows, (size_t)(step - 1));
                top = t > max_top ? max_top : t;
            } else {
                pending_g = 1;
            }
        } else if (key == 'G' || key == ES_KEY_END) {
            if (had_count) {
                size_t t = es_vrow_for_line(&vrows, (size_t)(step - 1));
                top = t > max_top ? max_top : t;
            } else {
                top = max_top;
            }
        } else if (key == ES_KEY_HOME) {
            top = 0;
        } else if (key == 'd' || key == ES_KEY_CTRL_D) {
            size_t half = (size_t)(view_rows > 2 ? view_rows / 2 : 1);
            top = (top + half < max_top) ? (top + half) : max_top;
        } else if (key == 'u' || key == ES_KEY_CTRL_U) {
            size_t half = (size_t)(view_rows > 2 ? view_rows / 2 : 1);
            top = (top > half) ? (top - half) : 0;
        } else if (key == 'f' || key == ' ' || key == ES_KEY_CTRL_F || key == 2051) {
            size_t pg = (size_t)(view_rows > 1 ? view_rows - 1 : 1);
            top = (top + pg < max_top) ? (top + pg) : max_top;
        } else if (key == 'b' || key == ES_KEY_CTRL_B || key == 2050) {
            size_t pg = (size_t)(view_rows > 1 ? view_rows - 1 : 1);
            top = (top > pg) ? (top - pg) : 0;
        } else if (key == '/') {
            mode = 1;
            input_buf[0] = '\0';
            input_len = 0;
        } else if (key == '?') {
            mode = 2;
            input_buf[0] = '\0';
            input_len = 0;
        } else if (key == ':') {
            mode = 3;
            input_buf[0] = '\0';
            input_len = 0;
        } else if (key == 'n' && search_q[0]) {
            size_t cur_line = (vrows.count > 0 && top < vrows.count) ? vrows.items[top].line_idx : 0;
            size_t start = search_dir > 0 ? (cur_line + 1 < ls.count ? cur_line + 1 : 0) : (cur_line > 0 ? cur_line - 1 : ls.count - 1);
            int m = es_find_match_idx(&ls, search_q, start, search_dir);
            if (m >= 0) {
                top = es_vrow_for_line(&vrows, (size_t)m);
                if (top > max_top) top = max_top;
            }
        } else if (key == 'N' && search_q[0]) {
            int rev = -search_dir;
            size_t cur_line = (vrows.count > 0 && top < vrows.count) ? vrows.items[top].line_idx : 0;
            size_t start = rev > 0 ? (cur_line + 1 < ls.count ? cur_line + 1 : 0) : (cur_line > 0 ? cur_line - 1 : ls.count - 1);
            int m = es_find_match_idx(&ls, search_q, start, rev);
            if (m >= 0) {
                top = es_vrow_for_line(&vrows, (size_t)m);
                if (top > max_top) top = max_top;
            }
        } else if (key == ES_KEY_ESC) {
            if (search_q[0]) {
                search_q[0] = '\0';
                search_dirty = 1;
            }
        }
    }

    const char *leave_seq = "\x1b[?25h\x1b[?1049l";
    es_write_all(tty_fd, leave_seq, strlen(leave_seq));
    tcsetattr(tty_fd, TCSADRAIN, &old_t);
    close(tty_fd);

    free(vrows.items);
    free(block_states);
    free(frame.buf);
    free(hl.buf);
    es_lines_free(&ls);
    return ES_EXIT_OK;
}


static int es_skip_dir_default(const char *name, int show_hidden) {
    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0 || strcmp(name, ".git") == 0) {
        return 1;
    }
    if (!show_hidden && name[0] == '.') {
        return 1;
    }
    if (!show_hidden && (strcmp(name, "node_modules") == 0 || strcmp(name, "target") == 0 ||
                         strcmp(name, "__pycache__") == 0)) {
        return 1;
    }
    return 0;
}

static int es_rg_is_binary(const char *buf, size_t n) {
    size_t lim = n < 4096 ? n : 4096;
    for (size_t i = 0; i < lim; i++) {
        if (buf[i] == '\0') {
            return 1;
        }
    }
    return 0;
}

static int es_word_boundary_at(const char *s, size_t len, size_t start, size_t mlen) {
    if (start > 0) {
        unsigned char p = (unsigned char)s[start - 1];
        if (isalnum(p) || p == '_' || p >= 0x80) {
            return 0;
        }
    }
    size_t end = start + mlen;
    if (end < len) {
        unsigned char q = (unsigned char)s[end];
        if (isalnum(q) || q == '_' || q >= 0x80) {
            return 0;
        }
    }
    return 1;
}

typedef struct {
    const char *pattern;
    size_t pat_len;
    regex_t re;
    int use_regex;
    int fixed;
    int ignore_case;
    int invert;
    int word;
    int files_only;
    int count_only;
    int show_hidden;
    int use_color;
    int max_count;
    const char *glob_pat;
    const char *ext_pat;
    int total_matches;
} es_rg_opts;

static int es_literal_match_at(const char *hay, size_t hlen, size_t pos, const char *pat, size_t plen, int ignore_case, size_t *out_end) {
    if (plen == 0 || pos >= hlen) {
        return 0;
    }
    if (!ignore_case) {
        if (pos + plen <= hlen && memcmp(hay + pos, pat, plen) == 0) {
            if (out_end) *out_end = pos + plen;
            return 1;
        }
        return 0;
    }
    size_t hi = pos;
    size_t pi = 0;
    while (pi < plen) {
        if (hi >= hlen) {
            return 0;
        }
        size_t hstep = 0, pstep = 0;
        unsigned int hc = es_utf8_cp_at(hay + hi, hlen - hi, &hstep);
        unsigned int pc = es_utf8_cp_at(pat + pi, plen - pi, &pstep);
        if (hstep == 0 || pstep == 0) {
            return 0;
        }
        if (es_cp_lower(hc) != es_cp_lower(pc)) {
            return 0;
        }
        hi += hstep;
        pi += pstep;
    }
    if (out_end) *out_end = hi;
    return 1;
}

static int es_is_ascii_buf(const char *s, size_t len) {
    for (size_t i = 0; i < len; i++) {
        if ((unsigned char)s[i] >= 0x80) return 0;
    }
    return 1;
}

static inline unsigned char es_ascii_lc(unsigned char c) {
    return (c >= 'A' && c <= 'Z') ? (unsigned char)(c + ('a' - 'A')) : c;
}

static int es_rg_find_span(const es_rg_opts *opt, const char *line, size_t len, size_t from, size_t *out_s, size_t *out_e) {
    if (opt->fixed) {
        size_t plen = opt->pat_len;
        if (plen == 0 || from >= len || len - from < plen) {
            return 0;
        }
        const char *pat = opt->pattern;
        if (!opt->ignore_case) {
            unsigned char first = (unsigned char)pat[0];
            size_t limit = len - plen;
            size_t i = from;
            while (i <= limit) {
                const char *hit = (const char *)memchr(line + i, first, limit - i + 1);
                if (!hit) return 0;
                size_t pos = (size_t)(hit - line);
                if (plen == 1 || memcmp(hit + 1, pat + 1, plen - 1) == 0) {
                    if (!opt->word || es_word_boundary_at(line, len, pos, plen)) {
                        *out_s = pos;
                        *out_e = pos + plen;
                        return 1;
                    }
                }
                i = pos + 1;
            }
            return 0;
        }
        if (es_is_ascii_buf(pat, plen)) {
            unsigned char f0 = es_ascii_lc((unsigned char)pat[0]);
            size_t limit = len - plen;
            for (size_t i = from; i <= limit; i++) {
                if (es_ascii_lc((unsigned char)line[i]) != f0) continue;
                size_t j = 1;
                while (j < plen && es_ascii_lc((unsigned char)line[i + j]) == es_ascii_lc((unsigned char)pat[j])) {
                    j++;
                }
                if (j == plen) {
                    if (!opt->word || es_word_boundary_at(line, len, i, plen)) {
                        *out_s = i;
                        *out_e = i + plen;
                        return 1;
                    }
                }
            }
            return 0;
        }
        for (size_t i = from; i < len; ) {
            size_t mend = i;
            if (es_literal_match_at(line, len, i, pat, plen, 1, &mend)) {
                size_t mlen = mend - i;
                if (!opt->word || es_word_boundary_at(line, len, i, mlen)) {
                    *out_s = i;
                    *out_e = mend;
                    return 1;
                }
            }
            size_t step = 0;
            es_utf8_cp_at(line + i, len - i, &step);
            i += (step > 0 ? step : 1);
        }
        return 0;
    }
    size_t pos = from;
    regmatch_t rm;
    while (pos <= len) {
        int eflags = pos > 0 ? REG_NOTBOL : 0;
        if (regexec(&opt->re, line + pos, 1, &rm, eflags) != 0) {
            break;
        }
        if (rm.rm_so < 0 || rm.rm_eo < rm.rm_so) {
            break;
        }
        size_t ms = pos + (size_t)rm.rm_so;
        size_t me = pos + (size_t)rm.rm_eo;
        if (me == ms) {
            if (pos >= len) break;
            pos++;
            continue;
        }
        if (!opt->word || es_word_boundary_at(line, len, ms, me - ms)) {
            *out_s = ms;
            *out_e = me;
            return 1;
        }
        pos = ms + 1;
    }
    return 0;
}

static void es_rg_print_line(const es_rg_opts *opt, const char *path, size_t lno, const char *line, size_t len, int *printed_header) {
    if (opt->use_color && path && !*printed_header) {
        printf("\x1b[1;38;5;176m%s\x1b[0m\n", path);
        *printed_header = 1;
    }
    int skip_lno = (!path && es_line_has_num_prefix(line, len));
    if (!skip_lno) {
        if (opt->use_color) {
            if (path) {
                printf("\x1b[38;5;114m%zu\x1b[38;5;240m:\x1b[0m ", lno);
            } else {
                printf("\x1b[38;5;114m%zu\x1b[38;5;240m:\x1b[0m ", lno);
            }
        } else {
            if (path) {
                printf("%s:%zu:", path, lno);
            } else {
                printf("%zu:", lno);
            }
        }
    }
    if (!opt->use_color || opt->invert) {
        fwrite(line, 1, len, stdout);
        putchar('\n');
        return;
    }
    size_t pos = 0;
    size_t ms = 0, me = 0;
    while (pos < len && es_rg_find_span(opt, line, len, pos, &ms, &me)) {
        if (ms > pos) {
            fwrite(line + pos, 1, ms - pos, stdout);
        }
        printf("\x1b[1;38;5;203m");
        fwrite(line + ms, 1, me - ms, stdout);
        printf("\x1b[0m");
        pos = me;
    }
    if (pos < len) {
        fwrite(line + pos, 1, len - pos, stdout);
    }
    putchar('\n');
}

static int es_rg_ext_match(const char *path, const char *ext) {
    if (!ext || !*ext) return 1;
    const char *base = es_path_basename(path);
    const char *dot = strrchr(base, '.');
    if (!dot || dot[1] == '\0') return 0;
    return strcasecmp(dot + 1, ext) == 0;
}

static void es_rg_search_stream(es_rg_opts *opt, FILE *fp, const char *path) {
    if (fp != stdin) {
        setvbuf(fp, NULL, _IOFBF, 65536);
    }
    char *line = NULL;
    size_t cap = 0;
    ssize_t n;
    size_t lno = 0;
    int file_matches = 0;
    int printed_header = 0;
    int first_chunk = 1;
    while ((n = getline(&line, &cap, fp)) >= 0) {
        if (first_chunk) {
            first_chunk = 0;
            if (es_rg_is_binary(line, (size_t)n)) {
                break;
            }
        }
        lno++;
        size_t len = (size_t)n;
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            len--;
        }
        line[len] = '\0';
        size_t ms = 0, me = 0;
        int matched = es_rg_find_span(opt, line, len, 0, &ms, &me);
        if (opt->invert) {
            matched = !matched;
        }
        if (!matched) {
            continue;
        }
        file_matches++;
        opt->total_matches++;
        if (opt->files_only) {
            if (path) {
                if (opt->use_color) {
                    printf("\x1b[1;38;5;176m%s\x1b[0m\n", path);
                } else {
                    printf("%s\n", path);
                }
            }
            break;
        }
        if (!opt->count_only) {
            es_rg_print_line(opt, path, lno, line, len, &printed_header);
        }
        if (opt->max_count > 0 && file_matches >= opt->max_count) {
            break;
        }
    }
    if (opt->count_only && file_matches > 0) {
        if (path) {
            if (opt->use_color) {
                printf("\x1b[1;38;5;176m%s\x1b[38;5;240m:\x1b[38;5;114m%d\x1b[0m\n", path, file_matches);
            } else {
                printf("%s:%d\n", path, file_matches);
            }
        } else {
            printf("%d\n", file_matches);
        }
    }
    if (printed_header) {
        putchar('\n');
    }
    free(line);
}

static const char *es_path_ext_ptr(const char *path) {
    const char *base = es_path_basename(path);
    const char *dot = strrchr(base, '.');
    if (!dot || dot == base || dot[1] == '\0') {
        return "";
    }
    return dot + 1;
}

static int es_rg_cmp_path(const void *a, const void *b) {
    const char *pa = *(const char *const *)a;
    const char *pb = *(const char *const *)b;
    const char *ea = es_path_ext_ptr(pa);
    const char *eb = es_path_ext_ptr(pb);
    int ha = (ea[0] != '\0');
    int hb = (eb[0] != '\0');
    if (ha != hb) {
        return hb - ha;
    }
    if (ha && hb) {
        int ec = strcasecmp(ea, eb);
        if (ec != 0) return ec;
    }
    int pc = strcasecmp(pa, pb);
    if (pc != 0) return pc;
    return strcmp(pa, pb);
}

static void es_rg_walk_dir(es_rg_opts *opt, const char *path, int depth, es_lines *files) {
    if (depth > 64) return;
    if (strcmp(es_path_basename(path), ".git") == 0) return;
    DIR *d = opendir(path);
    if (!d) return;
    size_t pl = strlen(path);
    int is_dot = (pl == 1 && path[0] == '.');
    int is_root = (pl == 1 && path[0] == '/');
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (es_skip_dir_default(de->d_name, opt->show_hidden)) {
            continue;
        }
        unsigned char dt = de->d_type;
        if (dt == DT_LNK || dt == DT_FIFO || dt == DT_SOCK || dt == DT_CHR || dt == DT_BLK) {
            continue;
        }
        char child[ES_MAX_PATH];
        size_t nl = strlen(de->d_name);
        size_t clen;
        if (is_dot) {
            if (nl + 1 >= sizeof(child)) continue;
            memcpy(child, de->d_name, nl + 1);
            clen = nl;
        } else if (is_root) {
            if (nl + 2 >= sizeof(child)) continue;
            child[0] = '/';
            memcpy(child + 1, de->d_name, nl + 1);
            clen = nl + 1;
        } else {
            size_t need = pl + (path[pl - 1] != '/' ? 1 : 0) + nl + 1;
            if (need >= sizeof(child)) continue;
            memcpy(child, path, pl);
            size_t off = pl;
            if (path[pl - 1] != '/') child[off++] = '/';
            memcpy(child + off, de->d_name, nl + 1);
            clen = off + nl;
        }
        if (dt == DT_REG) {
            if (opt->glob_pat && fnmatch(opt->glob_pat, de->d_name, 0) != 0) continue;
            if (opt->ext_pat && !es_rg_ext_match(de->d_name, opt->ext_pat)) continue;
            es_lines_push(files, child, clen);
            continue;
        }
        if (dt == DT_DIR) {
            es_rg_walk_dir(opt, child, depth + 1, files);
            continue;
        }
        struct stat st;
        if (lstat(child, &st) != 0) continue;
        if (S_ISREG(st.st_mode)) {
            if (opt->glob_pat && fnmatch(opt->glob_pat, de->d_name, 0) != 0) continue;
            if (opt->ext_pat && !es_rg_ext_match(de->d_name, opt->ext_pat)) continue;
            es_lines_push(files, child, clen);
        } else if (S_ISDIR(st.st_mode)) {
            es_rg_walk_dir(opt, child, depth + 1, files);
        }
    }
    closedir(d);
}

static void es_rg_walk(es_rg_opts *opt, const char *path, int depth, es_lines *files) {
    if (depth > 64) return;
    struct stat st;
    if (lstat(path, &st) != 0) return;
    if (S_ISLNK(st.st_mode)) return;
    if (S_ISREG(st.st_mode)) {
        const char *base = es_path_basename(path);
        if (opt->glob_pat && fnmatch(opt->glob_pat, base, 0) != 0) return;
        if (opt->ext_pat && !es_rg_ext_match(path, opt->ext_pat)) return;
        es_lines_push(files, path, strlen(path));
        return;
    }
    if (!S_ISDIR(st.st_mode)) return;
    es_rg_walk_dir(opt, path, depth, files);
}

static int bi_rg(int argc, char **argv) {
    es_rg_opts opt;
    memset(&opt, 0, sizeof(opt));
    opt.fixed = 1;
    opt.use_color = isatty(STDOUT_FILENO);
    opt.show_hidden = 1;
    int force_cs = 0;
    int force_ci = 0;
    const char *targets[ES_MAX_ARGS];
    int tcount = 0;
    int i = 1;
    while (i < argc) {
        const char *a = argv[i];
        if (strcmp(a, "--") == 0) {
            i++;
            break;
        }
        if (strcmp(a, "--color") == 0) { opt.use_color = 1; i++; continue; }
        if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            printf("usage: rg [options] <pattern> [path...]\n\n");
            printf("  -i, --ignore-case         Case-insensitive search\n");
            printf("  -s, --case-sensitive      Case-sensitive search\n");
            printf("  -F, --fixed-strings       Treat pattern as literal string (default)\n");
            printf("  -w, --word-regexp         Match whole words only\n");
            printf("  -v, --invert-match        Select non-matching lines\n");
            printf("  -n, --line-number         Show line numbers\n");
            printf("  -l, --files-with-matches  Print only matching filenames\n");
            printf("  -c, --count               Print match count per file\n");
            printf("  -m, --max-count <N>       Stop after N matches per file\n");
            printf("  -g, --glob <pat>          Filter files by glob pattern\n");
            printf("  -t, --type <ext>          Filter files by extension\n");
            printf("  -u, --hidden              Search hidden files and dirs (default)\n");
            printf("  --no-hidden               Skip hidden files and dirs\n");
            printf("  --color / --no-color      Force or disable colors\n");
            printf("  -h, --help                Show this help\n");
            return ES_EXIT_OK;
        }
        if (strcmp(a, "--no-hidden") == 0) { opt.show_hidden = 0; i++; continue; }
        if (strcmp(a, "--no-color") == 0) { opt.use_color = 0; i++; continue; }
        if (strcmp(a, "--hidden") == 0) { opt.show_hidden = 1; i++; continue; }
        if (strcmp(a, "--ignore-case") == 0) { force_ci = 1; i++; continue; }
        if (strcmp(a, "--case-sensitive") == 0) { force_cs = 1; i++; continue; }
        if (strcmp(a, "--fixed-strings") == 0) { opt.fixed = 1; i++; continue; }
        if (strcmp(a, "--files-with-matches") == 0) { opt.files_only = 1; i++; continue; }
        if (strcmp(a, "--count") == 0) { opt.count_only = 1; i++; continue; }
        if (strcmp(a, "--invert-match") == 0) { opt.invert = 1; i++; continue; }
        if (strcmp(a, "--word-regexp") == 0) { opt.word = 1; i++; continue; }
        if (strcmp(a, "--line-number") == 0) { i++; continue; }
        if ((strcmp(a, "-g") == 0 || strcmp(a, "--glob") == 0) && i + 1 < argc) {
            opt.glob_pat = argv[++i];
            i++;
            continue;
        }
        if ((strcmp(a, "-t") == 0 || strcmp(a, "--type") == 0) && i + 1 < argc) {
            opt.ext_pat = argv[++i];
            i++;
            continue;
        }
        if ((strcmp(a, "-m") == 0 || strcmp(a, "--max-count") == 0) && i + 1 < argc) {
            opt.max_count = atoi(argv[++i]);
            i++;
            continue;
        }
        if (a[0] == '-' && a[1] != '\0') {
            int unknown = 0;
            for (const char *f = a + 1; *f; f++) {
                if (*f == 'i') force_ci = 1;
                else if (*f == 's') force_cs = 1;
                else if (*f == 'n') {}
                else if (*f == 'l') opt.files_only = 1;
                else if (*f == 'c') opt.count_only = 1;
                else if (*f == 'F') opt.fixed = 1;
                else if (*f == 'v') opt.invert = 1;
                else if (*f == 'w') opt.word = 1;
                else if (*f == 'u' || *f == 'H') opt.show_hidden = 1;
                else { unknown = 1; break; }
            }
            if (!unknown) {
                i++;
                continue;
            }
        }
        break;
    }
    if (i >= argc) {
        fprintf(stderr, "rg: pattern required\n");
        return ES_EXIT_SYNTAX;
    }
    opt.pattern = argv[i++];
    opt.pat_len = strlen(opt.pattern);
    while (i < argc && tcount < ES_MAX_ARGS) {
        targets[tcount++] = argv[i++];
    }
    if (force_ci) {
        opt.ignore_case = 1;
    } else if (force_cs) {
        opt.ignore_case = 0;
    } else {
        opt.ignore_case = !es_has_upper(opt.pattern, opt.pat_len);
    }
    if (!opt.fixed) {
        int cflags = REG_EXTENDED | (opt.ignore_case ? REG_ICASE : 0);
        if (regcomp(&opt.re, opt.pattern, cflags) == 0) {
            opt.use_regex = 1;
        } else {
            opt.fixed = 1;
        }
    }
    if (tcount == 0 && !isatty(STDIN_FILENO)) {
        es_rg_search_stream(&opt, stdin, NULL);
    } else {
        es_lines files = { NULL, 0, 0 };
        if (tcount == 0) {
            es_rg_walk(&opt, ".", 0, &files);
        } else {
            for (int t = 0; t < tcount; t++) {
                es_rg_walk(&opt, targets[t], 0, &files);
            }
        }
        if (files.count > 1) {
            qsort(files.lines, files.count, sizeof(char *), es_rg_cmp_path);
        }
        for (size_t k = 0; k < files.count; k++) {
            FILE *fp = fopen(files.lines[k], "r");
            if (!fp) continue;
            es_rg_search_stream(&opt, fp, files.lines[k]);
            fclose(fp);
        }
        es_lines_free(&files);
    }
    if (opt.use_regex) {
        regfree(&opt.re);
    }
    fflush(stdout);
    return opt.total_matches > 0 ? ES_EXIT_OK : ES_EXIT_FAIL;
}

typedef struct {
    const char *pattern;
    size_t pat_len;
    regex_t re;
    int use_regex;
    int fixed;
    int use_glob;
    int ignore_case;
    int show_hidden;
    int use_color;
    int use_icons;
    int max_depth;
    char type_filter;
    const char *ext_filter;
    const char *exclude_pat;
    int total_found;
} es_fd_opts;

static int es_fd_match_name(const es_fd_opts *opt, const char *name, size_t *out_s, size_t *out_e) {
    if (!opt->pattern || opt->pat_len == 0) {
        *out_s = 0;
        *out_e = 0;
        return 1;
    }
    if (opt->use_glob) {
#ifdef FNM_CASEFOLD
        int flags = opt->ignore_case ? FNM_CASEFOLD : 0;
        if (fnmatch(opt->pattern, name, flags) == 0) {
            *out_s = 0;
            *out_e = strlen(name);
            return 1;
        }
#else
        if (opt->ignore_case) {
            char lpat[ES_MAX_PATH];
            char lname[ES_MAX_PATH];
            size_t pi = 0, ni = 0;
            while (opt->pattern[pi] && pi + 1 < sizeof(lpat)) {
                lpat[pi] = (char)tolower((unsigned char)opt->pattern[pi]);
                pi++;
            }
            lpat[pi] = '\0';
            while (name[ni] && ni + 1 < sizeof(lname)) {
                lname[ni] = (char)tolower((unsigned char)name[ni]);
                ni++;
            }
            lname[ni] = '\0';
            if (fnmatch(lpat, lname, 0) == 0) {
                *out_s = 0;
                *out_e = strlen(name);
                return 1;
            }
        } else if (fnmatch(opt->pattern, name, 0) == 0) {
            *out_s = 0;
            *out_e = strlen(name);
            return 1;
        }
#endif
        return 0;
    }
    size_t nlen = strlen(name);
    if (opt->fixed) {
        for (size_t i = 0; i < nlen; ) {
            size_t mend = i;
            if (es_literal_match_at(name, nlen, i, opt->pattern, opt->pat_len, opt->ignore_case, &mend)) {
                *out_s = i;
                *out_e = mend;
                return 1;
            }
            size_t step = 0;
            es_utf8_cp_at(name + i, nlen - i, &step);
            i += (step > 0 ? step : 1);
        }
        return 0;
    }
    regmatch_t rm;
    if (regexec(&opt->re, name, 1, &rm, 0) == 0 && rm.rm_so >= 0) {
        *out_s = (size_t)rm.rm_so;
        *out_e = (size_t)rm.rm_eo;
        return 1;
    }
    return 0;
}

static void es_fd_print_entry(const es_fd_opts *opt, const char *path, const struct stat *lst, size_t ms, size_t me) {
    const char *base = es_path_basename(path);
    size_t plen = strlen(path);
    size_t blen = strlen(base);
    size_t dir_len = (plen > blen) ? (plen - blen) : 0;

    es_ls_item it;
    memset(&it, 0, sizeof(it));
    it.name = (char *)base;
    it.lst = *lst;
    it.is_dir = S_ISDIR(lst->st_mode);
    it.is_link = S_ISLNK(lst->st_mode);
    it.is_exec = !it.is_dir && !it.is_link && (lst->st_mode & 0111);

    if (!opt->use_color) {
        printf("%s%s\n", path, it.is_dir ? "/" : "");
        return;
    }
    const char *col = ls_color(&it);
    if (opt->use_icons) {
        printf("%s%s\x1b[0m ", col, lsd_icon(&it));
    }
    if (dir_len > 0) {
        printf("\x1b[38;5;244m");
        fwrite(path, 1, dir_len, stdout);
        printf("\x1b[0m");
    }
    if (me > ms && me <= blen) {
        printf("%s", col);
        if (ms > 0) fwrite(base, 1, ms, stdout);
        printf("\x1b[1;38;5;220;4m");
        fwrite(base + ms, 1, me - ms, stdout);
        printf("\x1b[0m%s", col);
        if (me < blen) fwrite(base + me, 1, blen - me, stdout);
    } else {
        printf("%s%s", col, base);
    }
    if (it.is_dir) {
        putchar('/');
    }
    printf("\x1b[0m\n");
}

typedef struct {
    char *path;
    struct stat lst;
    size_t ms;
    size_t me;
    int type_rank;
} es_fd_entry;

typedef struct {
    es_fd_entry *items;
    size_t count;
    size_t cap;
} es_fd_list;

static int es_fd_type_rank(const struct stat *st) {
    if (S_ISDIR(st->st_mode)) return 0;
    if (S_ISLNK(st->st_mode)) return 1;
    if (S_ISREG(st->st_mode) && (st->st_mode & 0111)) return 2;
    if (S_ISREG(st->st_mode)) return 3;
    return 4;
}

static void es_fd_list_push(es_fd_list *list, const char *path, const struct stat *lst, size_t ms, size_t me) {
    if (list->count >= list->cap) {
        size_t ncap = list->cap ? list->cap * 2 : 128;
        es_fd_entry *ni = realloc(list->items, ncap * sizeof(es_fd_entry));
        if (!ni) return;
        list->items = ni;
        list->cap = ncap;
    }
    char *cp = strdup(path);
    if (!cp) return;
    es_fd_entry *e = &list->items[list->count++];
    e->path = cp;
    e->lst = *lst;
    e->ms = ms;
    e->me = me;
    e->type_rank = es_fd_type_rank(lst);
}

static void es_fd_list_free(es_fd_list *list) {
    for (size_t i = 0; i < list->count; i++) {
        free(list->items[i].path);
    }
    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->cap = 0;
}

static int es_fd_cmp_entry(const void *a, const void *b) {
    const es_fd_entry *ea = (const es_fd_entry *)a;
    const es_fd_entry *eb = (const es_fd_entry *)b;
    if (ea->type_rank != eb->type_rank) {
        return ea->type_rank - eb->type_rank;
    }
    if (ea->type_rank == 2 || ea->type_rank == 3) {
        const char *xa = es_path_ext_ptr(ea->path);
        const char *xb = es_path_ext_ptr(eb->path);
        int ha = (xa[0] != '\0');
        int hb = (xb[0] != '\0');
        if (ha != hb) {
            return hb - ha;
        }
        if (ha && hb) {
            int ec = strcasecmp(xa, xb);
            if (ec != 0) return ec;
        }
    }
    int pc = strcasecmp(ea->path, eb->path);
    if (pc != 0) return pc;
    return strcmp(ea->path, eb->path);
}

static void es_fd_walk(es_fd_opts *opt, const char *path, int depth, es_fd_list *list) {
    if (opt->max_depth >= 0 && depth > opt->max_depth) {
        return;
    }
    if (strcmp(es_path_basename(path), ".git") == 0) {
        return;
    }
    DIR *d = opendir(path);
    if (!d) return;
    size_t pl = strlen(path);
    int is_dot = (pl == 1 && path[0] == '.');
    int is_root = (pl == 1 && path[0] == '/');
    int can_descend = (opt->max_depth < 0 || depth < opt->max_depth);
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (es_skip_dir_default(de->d_name, opt->show_hidden)) {
            continue;
        }
        if (opt->exclude_pat && fnmatch(opt->exclude_pat, de->d_name, 0) == 0) {
            continue;
        }
        unsigned char dt = de->d_type;
        int known = (dt != DT_UNKNOWN);
        int dt_dir = (known && dt == DT_DIR);
        int dt_reg = (known && dt == DT_REG);
        int dt_lnk = (known && dt == DT_LNK);
        if (known && !dt_dir) {
            int pre_type_ok = 1;
            if (opt->type_filter == 'f' || opt->type_filter == 'x') pre_type_ok = dt_reg;
            else if (opt->type_filter == 'd') pre_type_ok = 0;
            else if (opt->type_filter == 'l') pre_type_ok = dt_lnk;
            if (!pre_type_ok) continue;
            if (opt->ext_filter && (!dt_reg || !es_rg_ext_match(de->d_name, opt->ext_filter))) continue;
            size_t ms = 0, me = 0;
            if (!es_fd_match_name(opt, de->d_name, &ms, &me)) continue;
            char child[ES_MAX_PATH];
            size_t nl = strlen(de->d_name);
            if (is_dot) {
                if (nl + 1 >= sizeof(child)) continue;
                memcpy(child, de->d_name, nl + 1);
            } else if (is_root) {
                if (nl + 2 >= sizeof(child)) continue;
                child[0] = '/';
                memcpy(child + 1, de->d_name, nl + 1);
            } else {
                size_t off = pl + (path[pl - 1] != '/' ? 1 : 0);
                if (off + nl + 1 >= sizeof(child)) continue;
                memcpy(child, path, pl);
                if (path[pl - 1] != '/') child[pl] = '/';
                memcpy(child + off, de->d_name, nl + 1);
            }
            struct stat lst;
            if (lstat(child, &lst) != 0) continue;
            if (opt->type_filter == 'x' && !(S_ISREG(lst.st_mode) && (lst.st_mode & 0111))) continue;
            opt->total_found++;
            es_fd_list_push(list, child, &lst, ms, me);
            continue;
        }
        char child[ES_MAX_PATH];
        size_t nl = strlen(de->d_name);
        if (is_dot) {
            if (nl + 1 >= sizeof(child)) continue;
            memcpy(child, de->d_name, nl + 1);
        } else if (is_root) {
            if (nl + 2 >= sizeof(child)) continue;
            child[0] = '/';
            memcpy(child + 1, de->d_name, nl + 1);
        } else {
            size_t off = pl + (path[pl - 1] != '/' ? 1 : 0);
            if (off + nl + 1 >= sizeof(child)) continue;
            memcpy(child, path, pl);
            if (path[pl - 1] != '/') child[pl] = '/';
            memcpy(child + off, de->d_name, nl + 1);
        }
        struct stat lst;
        if (lstat(child, &lst) != 0) continue;
        int is_dir = S_ISDIR(lst.st_mode);
        int is_reg = S_ISREG(lst.st_mode);
        int is_lnk = S_ISLNK(lst.st_mode);
        int is_exe = is_reg && (lst.st_mode & 0111);

        int type_ok = 1;
        if (opt->type_filter == 'f') type_ok = is_reg;
        else if (opt->type_filter == 'd') type_ok = is_dir;
        else if (opt->type_filter == 'l') type_ok = is_lnk;
        else if (opt->type_filter == 'x') type_ok = is_exe;

        int ext_ok = 1;
        if (opt->ext_filter) {
            ext_ok = is_reg && es_rg_ext_match(de->d_name, opt->ext_filter);
        }

        size_t ms = 0, me = 0;
        if (type_ok && ext_ok && es_fd_match_name(opt, de->d_name, &ms, &me)) {
            opt->total_found++;
            es_fd_list_push(list, child, &lst, ms, me);
        }
        if (is_dir && !is_lnk && can_descend) {
            es_fd_walk(opt, child, depth + 1, list);
        }
    }
    closedir(d);
}

static int bi_fd(int argc, char **argv) {
    es_fd_opts opt;
    memset(&opt, 0, sizeof(opt));
    opt.fixed = 1;
    opt.use_color = isatty(STDOUT_FILENO);
    opt.use_icons = g_es.ls_icons_enabled;
    opt.show_hidden = 1;
    opt.max_depth = -1;
    int force_ci = 0;
    int force_cs = 0;
    const char *targets[ES_MAX_ARGS];
    int tcount = 0;
    int i = 1;
    while (i < argc) {
        const char *a = argv[i];
        if (strcmp(a, "--") == 0) {
            i++;
            break;
        }
        if (strcmp(a, "--color") == 0) { opt.use_color = 1; i++; continue; }
        if (strcmp(a, "--no-color") == 0) { opt.use_color = 0; i++; continue; }
        if (strcmp(a, "--icons") == 0) { opt.use_icons = 1; i++; continue; }
        if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            printf("usage: fd [options] [pattern] [path...]\n\n");
            printf("  -t, --type <f|d|l|x>      Filter by file, dir, symlink, executable\n");
            printf("  -e, --extension <ext>     Filter by file extension\n");
            printf("  -d, --max-depth <N>       Set maximum search depth\n");
            printf("  -E, --exclude <glob>      Exclude entries matching glob\n");
            printf("  -g, --glob                Match full name as glob pattern\n");
            printf("  -F, --fixed-strings       Treat pattern as literal string (default)\n");
            printf("  -i, --ignore-case         Case-insensitive search\n");
            printf("  -s, --case-sensitive      Case-sensitive search\n");
            printf("  -H, --hidden              Search hidden files and dirs (default)\n");
            printf("  --no-hidden               Skip hidden files and dirs\n");
            printf("  --icons / --no-icons      Enable or disable icons\n");
            printf("  --color / --no-color      Force or disable colors\n");
            printf("  -h, --help                Show this help\n");
            return ES_EXIT_OK;
        }
        if (strcmp(a, "--no-hidden") == 0) { opt.show_hidden = 0; i++; continue; }
        if (strcmp(a, "--no-icons") == 0) { opt.use_icons = 0; i++; continue; }
        if (strcmp(a, "--hidden") == 0) { opt.show_hidden = 1; i++; continue; }
        if (strcmp(a, "--ignore-case") == 0) { force_ci = 1; i++; continue; }
        if (strcmp(a, "--case-sensitive") == 0) { force_cs = 1; i++; continue; }
        if (strcmp(a, "--fixed-strings") == 0) { opt.fixed = 1; i++; continue; }
        if (strcmp(a, "--glob") == 0) { opt.use_glob = 1; i++; continue; }
        if ((strcmp(a, "-t") == 0 || strcmp(a, "--type") == 0) && i + 1 < argc) {
            opt.type_filter = argv[++i][0];
            i++;
            continue;
        }
        if ((strcmp(a, "-e") == 0 || strcmp(a, "--extension") == 0) && i + 1 < argc) {
            opt.ext_filter = argv[++i];
            if (opt.ext_filter[0] == '.') opt.ext_filter++;
            i++;
            continue;
        }
        if ((strcmp(a, "-d") == 0 || strcmp(a, "--max-depth") == 0) && i + 1 < argc) {
            opt.max_depth = atoi(argv[++i]);
            i++;
            continue;
        }
        if ((strcmp(a, "-E") == 0 || strcmp(a, "--exclude") == 0) && i + 1 < argc) {
            opt.exclude_pat = argv[++i];
            i++;
            continue;
        }
        if (a[0] == '-' && a[1] != '\0') {
            int unknown = 0;
            for (const char *f = a + 1; *f; f++) {
                if (*f == 'H') opt.show_hidden = 1;
                else if (*f == 'i') force_ci = 1;
                else if (*f == 's') force_cs = 1;
                else if (*f == 'F') opt.fixed = 1;
                else if (*f == 'g') opt.use_glob = 1;
                else { unknown = 1; break; }
            }
            if (!unknown) {
                i++;
                continue;
            }
        }
        break;
    }
    if (i < argc) {
        opt.pattern = argv[i++];
        opt.pat_len = strlen(opt.pattern);
    }
    while (i < argc && tcount < ES_MAX_ARGS) {
        targets[tcount++] = argv[i++];
    }
    if (force_ci) {
        opt.ignore_case = 1;
    } else if (force_cs) {
        opt.ignore_case = 0;
    } else if (opt.pattern) {
        opt.ignore_case = !es_has_upper(opt.pattern, opt.pat_len);
    }
    if (opt.pattern && opt.pat_len > 0 && !opt.fixed && !opt.use_glob) {
        int cflags = REG_EXTENDED | (opt.ignore_case ? REG_ICASE : 0);
        if (regcomp(&opt.re, opt.pattern, cflags) == 0) {
            opt.use_regex = 1;
        } else {
            opt.fixed = 1;
        }
    }
    es_fd_list list = { NULL, 0, 0 };
    if (tcount == 0) {
        es_fd_walk(&opt, ".", 0, &list);
    } else {
        for (int t = 0; t < tcount; t++) {
            es_fd_walk(&opt, targets[t], 0, &list);
        }
    }
    if (list.count > 1) {
        qsort(list.items, list.count, sizeof(es_fd_entry), es_fd_cmp_entry);
    }
    for (size_t k = 0; k < list.count; k++) {
        es_fd_print_entry(&opt, list.items[k].path, &list.items[k].lst, list.items[k].ms, list.items[k].me);
    }
    es_fd_list_free(&list);
    if (opt.use_regex) {
        regfree(&opt.re);
    }
    fflush(stdout);
    return opt.total_found > 0 ? ES_EXIT_OK : ES_EXIT_FAIL;
}

typedef struct {
    int show_all;
    int dirs_only;
    int max_depth;
    int show_numbers;
    int simple;
    int use_color;
    int use_icons;
    const char *excludes[16];
    int exclude_count;
    size_t index;
    size_t dir_count;
    size_t file_count;
} es_tre_opts;

typedef struct {
    char *name;
    struct stat lst;
    int type_rank;
} es_tre_entry;

static int es_tre_cmp_entry(const void *a, const void *b) {
    const es_tre_entry *ea = (const es_tre_entry *)a;
    const es_tre_entry *eb = (const es_tre_entry *)b;
    if (ea->type_rank != eb->type_rank) {
        return ea->type_rank - eb->type_rank;
    }
    int c = strcasecmp(ea->name, eb->name);
    if (c != 0) return c;
    return strcmp(ea->name, eb->name);
}

static int es_tre_should_skip(const es_tre_opts *opt, const char *name) {
    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0 || strcmp(name, ".git") == 0) {
        return 1;
    }
    if (!opt->show_all && name[0] == '.') {
        return 1;
    }
    if (!opt->simple && (strcmp(name, "node_modules") == 0 || strcmp(name, "target") == 0 ||
                         strcmp(name, "__pycache__") == 0)) {
        return 1;
    }
    for (int i = 0; i < opt->exclude_count; i++) {
        if (fnmatch(opt->excludes[i], name, 0) == 0) {
            return 1;
        }
    }
    return 0;
}

static void es_tre_print_node(es_tre_opts *opt, const char *prefix, int has_branch, int is_last,
                              const char *display_name, const char *full_path, const struct stat *lst) {
    es_ls_item it;
    memset(&it, 0, sizeof(it));
    it.name = (char *)es_path_basename(display_name);
    it.lst = *lst;
    it.is_dir = S_ISDIR(lst->st_mode);
    it.is_link = S_ISLNK(lst->st_mode);
    it.is_exec = !it.is_dir && !it.is_link && (lst->st_mode & 0111);

    if (has_branch) {
        if (opt->use_color) {
            printf("\x1b[38;5;240m%s%s\x1b[0m", prefix, is_last ? "└── " : "├── ");
        } else {
            printf("%s%s", prefix, is_last ? "└── " : "├── ");
        }
    }
    if (opt->show_numbers) {
        if (opt->use_color) {
            printf("\x1b[38;5;244m[%zu]\x1b[0m ", opt->index++);
        } else {
            printf("[%zu] ", opt->index++);
        }
    }
    if (opt->use_color) {
        const char *col = ls_color(&it);
        if (opt->use_icons) {
            printf("%s%s\x1b[0m ", col, lsd_icon(&it));
        }
        printf("%s%s%s\x1b[0m", col, display_name, it.is_dir ? "/" : "");
    } else {
        printf("%s%s", display_name, it.is_dir ? "/" : "");
    }
    if (it.is_link && full_path) {
        char target[ES_MAX_PATH];
        ssize_t n = readlink(full_path, target, sizeof(target) - 1);
        if (n > 0) {
            target[n] = '\0';
            if (opt->use_color) {
                printf(" \x1b[38;5;244m-> %s\x1b[0m", target);
            } else {
                printf(" -> %s", target);
            }
        }
    }
    putchar('\n');
}

static void es_tre_build_child(const char *path, size_t pl, int is_dot, int is_root, const char *name, char *out, size_t out_sz) {
    size_t nl = strlen(name);
    if (is_dot) {
        if (nl + 1 >= out_sz) { out[0] = '\0'; return; }
        memcpy(out, name, nl + 1);
    } else if (is_root) {
        if (nl + 2 >= out_sz) { out[0] = '\0'; return; }
        out[0] = '/';
        memcpy(out + 1, name, nl + 1);
    } else {
        size_t off = pl + (path[pl - 1] != '/' ? 1 : 0);
        if (off + nl + 1 >= out_sz) { out[0] = '\0'; return; }
        memcpy(out, path, pl);
        if (path[pl - 1] != '/') out[pl] = '/';
        memcpy(out + off, name, nl + 1);
    }
}

static void es_tre_walk(es_tre_opts *opt, const char *path, char *prefix, size_t prefix_len, int depth) {
    if (opt->max_depth >= 0 && depth >= opt->max_depth) {
        return;
    }
    if (strcmp(es_path_basename(path), ".git") == 0) {
        return;
    }
    DIR *d = opendir(path);
    if (!d) return;

    size_t pl = strlen(path);
    int is_dot = (pl == 1 && path[0] == '.');
    int is_root = (pl == 1 && path[0] == '/');
    es_tre_entry *items = NULL;
    size_t count = 0;
    size_t cap = 0;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (es_tre_should_skip(opt, de->d_name)) {
            continue;
        }
        if (opt->dirs_only && de->d_type != DT_UNKNOWN && de->d_type != DT_DIR) {
            continue;
        }
        char child[ES_MAX_PATH];
        es_tre_build_child(path, pl, is_dot, is_root, de->d_name, child, sizeof(child));
        if (child[0] == '\0') continue;
        struct stat lst;
        if (lstat(child, &lst) != 0) {
            continue;
        }
        if (opt->dirs_only && !S_ISDIR(lst.st_mode)) {
            continue;
        }
        if (count >= cap) {
            size_t ncap = cap ? cap * 2 : 64;
            es_tre_entry *ni = realloc(items, ncap * sizeof(es_tre_entry));
            if (!ni) continue;
            items = ni;
            cap = ncap;
        }
        items[count].name = strdup(de->d_name);
        if (!items[count].name) {
            continue;
        }
        items[count].lst = lst;
        items[count].type_rank = es_fd_type_rank(&lst);
        count++;
    }
    closedir(d);

    if (count > 1) {
        qsort(items, count, sizeof(es_tre_entry), es_tre_cmp_entry);
    }
    int can_descend = (opt->max_depth < 0 || depth + 1 < opt->max_depth);
    for (size_t k = 0; k < count; k++) {
        int is_last = (k + 1 == count);
        int is_dir = S_ISDIR(items[k].lst.st_mode);
        int is_lnk = S_ISLNK(items[k].lst.st_mode);
        char child[ES_MAX_PATH];
        const char *full_ptr = NULL;
        if (is_lnk || (is_dir && can_descend)) {
            es_tre_build_child(path, pl, is_dot, is_root, items[k].name, child, sizeof(child));
            if (child[0] != '\0') full_ptr = child;
        }
        es_tre_print_node(opt, prefix, 1, is_last, items[k].name, full_ptr, &items[k].lst);
        if (is_dir) opt->dir_count++;
        else opt->file_count++;
        if (is_dir && !is_lnk && can_descend && full_ptr) {
            const char *seg = is_last ? "    " : "│   ";
            size_t slen = strlen(seg);
            if (prefix_len + slen < ES_MAX_PATH) {
                memcpy(prefix + prefix_len, seg, slen + 1);
                es_tre_walk(opt, full_ptr, prefix, prefix_len + slen, depth + 1);
                prefix[prefix_len] = '\0';
            }
        }
        free(items[k].name);
    }
    free(items);
}

static int bi_tre(int argc, char **argv) {
    es_tre_opts opt;
    memset(&opt, 0, sizeof(opt));
    opt.max_depth = -1;
    opt.use_color = isatty(STDOUT_FILENO);
    opt.use_icons = g_es.ls_icons_enabled;
    const char *targets[ES_MAX_ARGS];
    int tcount = 0;
    int i = 1;
    while (i < argc) {
        const char *a = argv[i];
        if (strcmp(a, "--") == 0) {
            i++;
            break;
        }
        if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
            printf("usage: tre [options] [path...]\n\n");
            printf("  -a, --all                 Show hidden files and directories (.git is always ignored)\n");
            printf("  -d, --directories         Only list directories\n");
            printf("  -l, --limit <N>           Limit display depth of the directory tree\n");
            printf("  -L <N>                    Alias for --limit\n");
            printf("  -e, --editor              Number entries like tre-command ([0], [1], ...)\n");
            printf("  -E, --exclude <glob>      Exclude entries matching glob (repeatable)\n");
            printf("  -s, --simple              Do not skip node_modules, target, or __pycache__\n");
            printf("  --icons / --no-icons      Enable or disable icons\n");
            printf("  --color / --no-color      Force or disable colors\n");
            printf("  -h, --help                Show this help\n");
            return ES_EXIT_OK;
        }
        if (strcmp(a, "--all") == 0) { opt.show_all = 1; i++; continue; }
        if (strcmp(a, "--directories") == 0) { opt.dirs_only = 1; i++; continue; }
        if (strcmp(a, "--editor") == 0 || strcmp(a, "--number") == 0) { opt.show_numbers = 1; i++; continue; }
        if (strcmp(a, "--simple") == 0) { opt.simple = 1; i++; continue; }
        if (strcmp(a, "--icons") == 0) { opt.use_icons = 1; i++; continue; }
        if (strcmp(a, "--no-icons") == 0) { opt.use_icons = 0; i++; continue; }
        if (strcmp(a, "--color") == 0) { opt.use_color = 1; i++; continue; }
        if (strcmp(a, "--no-color") == 0) { opt.use_color = 0; i++; continue; }
        if (strncmp(a, "--limit=", 8) == 0) {
            opt.max_depth = atoi(a + 8);
            if (opt.max_depth < 0) opt.max_depth = 0;
            i++;
            continue;
        }
        if ((strcmp(a, "-l") == 0 || strcmp(a, "-L") == 0 || strcmp(a, "--limit") == 0) && i + 1 < argc) {
            char *ep = NULL;
            long v = strtol(argv[++i], &ep, 10);
            if (!ep || *ep != '\0' || v < 0) {
                fprintf(stderr, "tre: invalid depth '%s'\n", argv[i]);
                return ES_EXIT_SYNTAX;
            }
            opt.max_depth = (int)v;
            i++;
            continue;
        }
        if ((strcmp(a, "-E") == 0 || strcmp(a, "--exclude") == 0) && i + 1 < argc) {
            if (opt.exclude_count < 16) {
                opt.excludes[opt.exclude_count++] = argv[++i];
            } else {
                i++;
            }
            i++;
            continue;
        }
        if (a[0] == '-' && a[1] != '\0') {
            int unknown = 0;
            for (const char *f = a + 1; *f; f++) {
                if (*f == 'a') opt.show_all = 1;
                else if (*f == 'd') opt.dirs_only = 1;
                else if (*f == 'e' || *f == 'n') opt.show_numbers = 1;
                else if (*f == 's') opt.simple = 1;
                else if (*f == 'c') opt.use_color = 1;
                else { unknown = 1; break; }
            }
            if (!unknown) {
                i++;
                continue;
            }
            fprintf(stderr, "tre: unknown option '%s'\n", a);
            return ES_EXIT_SYNTAX;
        }
        break;
    }
    while (i < argc && tcount < ES_MAX_ARGS) {
        targets[tcount++] = argv[i++];
    }
    if (tcount == 0) {
        targets[tcount++] = ".";
    }
    int rc = ES_EXIT_OK;
    for (int t = 0; t < tcount; t++) {
        struct stat st;
        if (lstat(targets[t], &st) != 0) {
            fprintf(stderr, "tre: %s: %s\n", targets[t], strerror(errno));
            rc = ES_EXIT_FAIL;
            continue;
        }
        if (strcmp(es_path_basename(targets[t]), ".git") == 0) {
            continue;
        }
        if (t > 0) putchar('\n');
        es_tre_print_node(&opt, "", 0, 0, targets[t], targets[t], &st);
        if (S_ISDIR(st.st_mode) && !S_ISLNK(st.st_mode)) {
            char prefix_buf[ES_MAX_PATH];
            prefix_buf[0] = '\0';
            es_tre_walk(&opt, targets[t], prefix_buf, 0, 0);
        }
    }
    fflush(stdout);
    return rc;
}

static int es_run_builtin(int argc, char **argv) {
    const char *cmd = argv[0];
    if (strcmp(cmd, "cd") == 0) return bi_cd(argc, argv);
    if (strcmp(cmd, "z") == 0) return bi_z(argc, argv);
    if (strcmp(cmd, "ls") == 0) return es_run_ls(argc, argv);
    if (strcmp(cmd, "pwd") == 0) return bi_pwd();
    if (strcmp(cmd, "exit") == 0) return bi_exit(argc, argv);
    if (strcmp(cmd, "echo") == 0) return g_es.reloading_config ? ES_EXIT_OK : bi_echo(argc, argv);
    if (strcmp(cmd, "set") == 0) return bi_set(argc, argv);
    if (strcmp(cmd, "export") == 0) return bi_export(argc, argv);
    if (strcmp(cmd, "unset") == 0) {
        for (int i = 1; i < argc; i++) es_unset_var(argv[i]);
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "env") == 0) {
        for (char **e = environ; *e; e++) printf("%s\n", *e);
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "alias") == 0) return bi_alias(argc, argv);
    if (strcmp(cmd, "unalias") == 0) {
        for (int i = 1; i < argc; i++) es_unset_alias(argv[i]);
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "include") == 0) {
        if (argc < 2) {
            fprintf(stderr, "include: filename required\n");
            return ES_EXIT_SYNTAX;
        }
        if (g_es.depth >= ES_MAX_DEPTH) {
            fprintf(stderr, "include: max depth exceeded\n");
            return ES_EXIT_FAIL;
        }
        int rc = ES_EXIT_OK;
        for (int i = 1; i < argc; i++) {
            char resolved[ES_MAX_PATH * 2];
            if (argv[i][0] == '/' || !g_es.script_dir || !g_es.script_dir[0]) {
                snprintf(resolved, sizeof(resolved), "%s", argv[i]);
            } else {
                snprintf(resolved, sizeof(resolved), "%s/%s", g_es.script_dir, argv[i]);
            }
            g_es.depth++;
            rc = es_exec_script(resolved);
            g_es.depth--;
        }
        return rc;
    }
    if (strcmp(cmd, "source") == 0 || strcmp(cmd, ".") == 0) {
        if (argc < 2) {
            if (!isatty(STDIN_FILENO)) {
                return ES_EXIT_OK;
            }
            fprintf(stderr, "source: filename required\n");
            return ES_EXIT_SYNTAX;
        }
        return es_exec_script(argv[1]);
    }
    if (strcmp(cmd, "history") == 0) {
        for (int i = 0; i < g_es.history_count; i++) printf("%4d  %s\n", i + 1, g_es.history[i]);
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "clear") == 0) {
        if (!g_es.reloading_config) {
            printf("\x1b[2J\x1b[H");
            fflush(stdout);
        }
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "type") == 0) {
        int rc = ES_EXIT_OK;
        for (int i = 1; i < argc; i++) {
            char *al = es_get_alias(argv[i]);
            if (al) printf("%s is aliased to '%s'\n", argv[i], al);
            else if (es_is_builtin(argv[i])) printf("%s is a shell builtin\n", argv[i]);
            else if (es_get_func(argv[i])) printf("%s is a shell function\n", argv[i]);
            else {
                char *p = es_find_in_path(argv[i]);
                if (p) { printf("%s is %s\n", argv[i], p); free(p); }
                else { printf("%s: not found\n", argv[i]); rc = ES_EXIT_FAIL; }
            }
        }
        return rc;
    }
    if (strcmp(cmd, "which") == 0) {
        int rc = ES_EXIT_OK;
        for (int i = 1; i < argc; i++) {
            char *p = es_find_in_path(argv[i]);
            if (p) { printf("%s\n", p); free(p); }
            else rc = ES_EXIT_FAIL;
        }
        return rc;
    }
    if (strcmp(cmd, "has") == 0) {
        if (argc < 2) return ES_EXIT_FAIL;
        for (int i = 1; i < argc; i++) {
            if (!es_is_builtin(argv[i]) && !es_get_alias(argv[i]) && !es_get_func(argv[i]) && !es_is_in_path(argv[i])) {
                return ES_EXIT_FAIL;
            }
        }
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "exists") == 0) {
        if (argc < 2) return ES_EXIT_FAIL;
        for (int i = 1; i < argc; i++) {
            char *v = es_get_var(argv[i]);
            if (!v || !*v) return ES_EXIT_FAIL;
        }
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "is_interactive") == 0) return g_es.interactive ? ES_EXIT_OK : ES_EXIT_FAIL;
    if (strcmp(cmd, "test") == 0 || strcmp(cmd, "[") == 0) return bi_test(argc, argv);
    if (strcmp(cmd, "printf") == 0) return g_es.reloading_config ? ES_EXIT_OK : bi_printf(argc, argv);
    if (strcmp(cmd, "command") == 0) return bi_command(argc, argv);
    if (strcmp(cmd, "read") == 0) {
        int raw = 0, i = 1;
        const char *prompt = NULL;
        while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
            if (strcmp(argv[i], "--") == 0) { i++; break; }
            if (strcmp(argv[i], "-r") == 0) { raw = 1; i++; }
            else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) { prompt = argv[i + 1]; i += 2; }
            else break;
        }
        if (prompt && isatty(STDIN_FILENO)) {
            fputs(prompt, stderr);
            fflush(stderr);
        }
        const char *var = (i < argc) ? argv[i] : "REPLY";
        char buf[ES_MAX_LINE];
        if (!fgets(buf, sizeof(buf), stdin)) return ES_EXIT_FAIL;
        size_t l = strlen(buf);
        while (l > 0 && (buf[l - 1] == '\n' || buf[l - 1] == '\r')) buf[--l] = '\0';
        if (!raw) {
            size_t r = 0, w = 0;
            while (r < l) {
                if (buf[r] == '\\' && r + 1 < l) r++;
                buf[w++] = buf[r++];
            }
            buf[w] = '\0';
        }
        es_set_var(var, buf, 0);
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "check") == 0) {
        return bi_check(argc, argv);
    }
    if (strcmp(cmd, "true") == 0 || strcmp(cmd, ":") == 0 || strcmp(cmd, "hash") == 0) return ES_EXIT_OK;
    if (strcmp(cmd, "false") == 0) return ES_EXIT_FAIL;
    if (strcmp(cmd, "ulimit") == 0) return bi_ulimit(argc, argv);
    if (strcmp(cmd, "umask") == 0) return bi_umask(argc, argv);
    if (strcmp(cmd, "kill") == 0) return bi_kill(argc, argv);
    if (strcmp(cmd, "wait") == 0) return bi_wait(argc, argv);
    if (strcmp(cmd, "pushd") == 0) return bi_pushd(argc, argv);
    if (strcmp(cmd, "popd") == 0) return bi_popd();
    if (strcmp(cmd, "dirs") == 0) return bi_dirs();
    if (strcmp(cmd, "shift") == 0) return bi_shift(argc, argv);
    if (strcmp(cmd, "eval") == 0) {
        if (argc < 2) return ES_EXIT_OK;
        char *joined = join_args(argc, argv, 1);
        int rc = es_exec_line(joined);
        free(joined);
        return rc;
    }
    if (strcmp(cmd, "exec") == 0) {
        if (argc < 2) return ES_EXIT_OK;
        char *p = es_find_in_path(argv[1]);
        if (!p) {
            fprintf(stderr, "exec: %s: not found\n", argv[1]);
            return ES_EXIT_NOT_FOUND;
        }
        execv(p, &argv[1]);
        fprintf(stderr, "exec: %s: %s\n", argv[1], strerror(errno));
        free(p);
        return ES_EXIT_NOT_EXEC;
    }
    if (strcmp(cmd, "builtin") == 0) {
        if (argc < 2) return ES_EXIT_OK;
        if (!es_is_builtin(argv[1])) {
            fprintf(stderr, "builtin: %s: not a shell builtin\n", argv[1]);
            return ES_EXIT_FAIL;
        }
        return es_run_builtin(argc - 1, argv + 1);
    }
    if (strcmp(cmd, "jobs") == 0) {
        es_reap_jobs(0);
        for (int i = 0; i < ES_MAX_JOBS; i++) {
            if (g_es.jobs[i].active) {
                printf("[%d] Running (%d)  %s\n", g_es.jobs[i].id, (int)g_es.jobs[i].pid, g_es.jobs[i].cmd ? g_es.jobs[i].cmd : "");
            }
        }
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "fg") == 0 || strcmp(cmd, "bg") == 0) {
        int is_fg = (strcmp(cmd, "fg") == 0);
        int target = -1;
        if (argc >= 2) {
            int id = atoi(argv[1][0] == '%' ? argv[1] + 1 : argv[1]);
            for (int i = 0; i < ES_MAX_JOBS; i++) {
                if (g_es.jobs[i].active && g_es.jobs[i].id == id) { target = i; break; }
            }
        } else {
            for (int i = ES_MAX_JOBS - 1; i >= 0; i--) {
                if (g_es.jobs[i].active) { target = i; break; }
            }
        }
        if (target < 0) {
            fprintf(stderr, "%s: no current job\n", cmd);
            return ES_EXIT_FAIL;
        }
        kill(g_es.jobs[target].pid, SIGCONT);
        if (is_fg) {
            int st = 0;
            es_waitpid_retry(g_es.jobs[target].pid, &st, 0);
            g_es.jobs[target].active = 0;
            free(g_es.jobs[target].cmd);
            g_es.jobs[target].cmd = NULL;
            return WIFEXITED(st) ? WEXITSTATUS(st) : ES_EXIT_FAIL;
        }
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "disown") == 0) {
        if (argc >= 2 && (strcmp(argv[1], "-a") == 0 || strcmp(argv[1], "--all") == 0)) {
            for (int i = 0; i < ES_MAX_JOBS; i++) {
                if (g_es.jobs[i].active) {
                    g_es.jobs[i].active = 0;
                    free(g_es.jobs[i].cmd);
                    g_es.jobs[i].cmd = NULL;
                }
            }
            return ES_EXIT_OK;
        }
        int target = -1;
        if (argc >= 2) {
            if (argv[1][0] == '%') {
                int id = atoi(argv[1] + 1);
                for (int i = 0; i < ES_MAX_JOBS; i++) {
                    if (g_es.jobs[i].active && g_es.jobs[i].id == id) { target = i; break; }
                }
            } else {
                pid_t pid = (pid_t)atol(argv[1]);
                for (int i = 0; i < ES_MAX_JOBS; i++) {
                    if (g_es.jobs[i].active && g_es.jobs[i].pid == pid) { target = i; break; }
                }
            }
        } else {
            for (int i = ES_MAX_JOBS - 1; i >= 0; i--) {
                if (g_es.jobs[i].active) { target = i; break; }
            }
        }
        if (target < 0) {
            return ES_EXIT_OK;
        }
        g_es.jobs[target].active = 0;
        free(g_es.jobs[target].cmd);
        g_es.jobs[target].cmd = NULL;
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "set_color") == 0) {
        for (int i = 1; i < argc; i++) {
            const char *c = argv[i];
            if (strcmp(c, "-o") == 0 || strcmp(c, "--bold") == 0) printf("\x1b[1m");
            else if (strcmp(c, "-d") == 0 || strcmp(c, "--dim") == 0) printf("\x1b[2m");
            else if (strcmp(c, "-u") == 0 || strcmp(c, "--underline") == 0) printf("\x1b[4m");
            else if (strcmp(c, "normal") == 0 || strcmp(c, "reset") == 0) printf("\x1b[0m");
            else if (strcmp(c, "black") == 0) printf("\x1b[30m");
            else if (strcmp(c, "red") == 0) printf("\x1b[31m");
            else if (strcmp(c, "green") == 0) printf("\x1b[32m");
            else if (strcmp(c, "yellow") == 0) printf("\x1b[33m");
            else if (strcmp(c, "blue") == 0) printf("\x1b[34m");
            else if (strcmp(c, "magenta") == 0) printf("\x1b[35m");
            else if (strcmp(c, "cyan") == 0) printf("\x1b[36m");
            else if (strcmp(c, "white") == 0) printf("\x1b[37m");
            else if (strcmp(c, "brblack") == 0) printf("\x1b[90m");
            else if (strcmp(c, "brred") == 0) printf("\x1b[91m");
            else if (strcmp(c, "brgreen") == 0) printf("\x1b[92m");
            else if (strcmp(c, "bryellow") == 0) printf("\x1b[93m");
            else if (strcmp(c, "brblue") == 0) printf("\x1b[94m");
            else if (strcmp(c, "brmagenta") == 0) printf("\x1b[95m");
            else if (strcmp(c, "brcyan") == 0) printf("\x1b[96m");
            else if (strcmp(c, "brwhite") == 0) printf("\x1b[97m");
        }
        fflush(stdout);
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "functions") == 0) {
        if (argc >= 2) {
            char *body = es_get_func(argv[1]);
            if (!body) return ES_EXIT_FAIL;
            printf("fn %s\n%s\nend\n", argv[1], body);
            return ES_EXIT_OK;
        }
        for (int i = 0; i < g_es.func_count; i++) {
            printf("%s\n", g_es.funcs[i].name);
        }
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "abbr") == 0) {
        if (argc == 1) {
            for (int i = 0; i < g_es.alias_count; i++) {
                printf("abbr -a %s '%s'\n", g_es.aliases[i].name, g_es.aliases[i].value);
            }
            return ES_EXIT_OK;
        }
        if ((strcmp(argv[1], "-a") == 0 || strcmp(argv[1], "--add") == 0) && argc >= 4) {
            char *val = join_args(argc, argv, 3);
            es_set_alias(argv[2], val);
            free(val);
            return ES_EXIT_OK;
        }
        if ((strcmp(argv[1], "-e") == 0 || strcmp(argv[1], "--erase") == 0) && argc >= 3) {
            es_unset_alias(argv[2]);
            return ES_EXIT_OK;
        }
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "commandline") == 0) {
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "count") == 0) {
        printf("%d\n", argc - 1);
        return (argc - 1 > 0) ? ES_EXIT_OK : ES_EXIT_FAIL;
    }
    if (strcmp(cmd, "return") == 0) {
        int code = (argc >= 2) ? atoi(argv[1]) : g_es.last_status;
        g_es.returning = 1;
        g_es.return_code = code;
        return code;
    }
    if (strcmp(cmd, "bind") == 0) {
        if (argc == 1) {
            for (int i = 0; i < g_es.bind_count; i++) {
                printf("bind %s \"%s\"\n", g_es.binds[i].spec, g_es.binds[i].cmd);
            }
            return ES_EXIT_OK;
        }
        if ((strcmp(argv[1], "-e") == 0 || strcmp(argv[1], "--erase") == 0) && argc >= 3) {
            es_erase_bind(argv[2]);
            return ES_EXIT_OK;
        }
        if (argc >= 3) {
            if (es_parse_key_spec(argv[1]) < 0) {
                fprintf(stderr, "bind: unknown key: %s\n", argv[1]);
                return ES_EXIT_FAIL;
            }
            es_set_bind(argv[1], argv[2]);
            return ES_EXIT_OK;
        }
        fprintf(stderr, "bind: usage: bind <key> \"<command>\" | bind -e <key>\n");
        return ES_EXIT_FAIL;
    }
    if (strcmp(cmd, "zoxide") == 0) {
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "__zoxide_z") == 0) {
        return bi_z(argc, argv);
    }
    if (strcmp(cmd, "fish_git_prompt") == 0) {
        char git[128] = "";
        es_get_git_branch(git, sizeof(git));
        if (git[0]) {
            fputs(git, stdout);
            fflush(stdout);
            return ES_EXIT_OK;
        }
        return ES_EXIT_FAIL;
    }
    if (strcmp(cmd, "prompt_pwd") == 0) {
        char cwd[ES_MAX_PATH];
        if (!getcwd(cwd, sizeof(cwd))) {
            return ES_EXIT_FAIL;
        }
        const char *home = getenv("HOME");
        if (home && *home && strncmp(cwd, home, strlen(home)) == 0) {
            size_t hlen = strlen(home);
            if (cwd[hlen] == '\0') {
                fputs("~", stdout);
            } else if (cwd[hlen] == '/') {
                printf("~%s", cwd + hlen);
            } else {
                fputs(cwd, stdout);
            }
        } else {
            fputs(cwd, stdout);
        }
        fflush(stdout);
        return ES_EXIT_OK;
    }
    if (strcmp(cmd, "open") == 0) {
        return bi_open(argc, argv);
    }
    if (strcmp(cmd, "get") == 0) {
        return bi_get(argc, argv);
    }
    if (strcmp(cmd, "rg") == 0) {
        return bi_rg(argc, argv);
    }
    if (strcmp(cmd, "fd") == 0) {
        return bi_fd(argc, argv);
    }
    if (strcmp(cmd, "tre") == 0) {
        return bi_tre(argc, argv);
    }
    if (strcmp(cmd, "help") == 0) {
        es_print_help();
        return ES_EXIT_OK;
    }
    return ES_EXIT_FAIL;
}

static void setup_signals(void) {
    signal(SIGINT, SIG_IGN);
    signal(SIGQUIT, SIG_IGN);
    signal(SIGTSTP, SIG_IGN);
    signal(SIGTTOU, SIG_IGN);
    signal(SIGTTIN, SIG_IGN);
    signal(SIGPIPE, SIG_IGN);
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sigwinch;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGWINCH, &sa, NULL);
}

int main(int argc, char **argv) {
    es_init_state();

    int opt_cmd = 0, arg_idx = 1;
    while (arg_idx < argc && argv[arg_idx][0] == '-' && argv[arg_idx][1] != '\0') {
        const char *a = argv[arg_idx];
        if (strcmp(a, "--") == 0) {
            arg_idx++;
            break;
        }
        if (strcmp(a, "--help") == 0 || strcmp(a, "-h") == 0) {
            es_print_help();
            es_free_state();
            return ES_EXIT_OK;
        }
        if (strcmp(a, "-c") == 0) {
            opt_cmd = 1;
            arg_idx++;
            break;
        }
        break;
    }
    if (opt_cmd) {
        if (arg_idx >= argc) {
            fprintf(stderr, "%s: -c requires a command\n", ES_NAME);
            es_free_state();
            return ES_EXIT_SYNTAX;
        }
        es_load_dirs();
        es_load_config();
        size_t total = 0;
        for (int i = arg_idx; i < argc; i++) {
            total += strlen(argv[i]) + 1;
        }
        char *cmd = malloc(total + 1);
        if (!cmd) {
            es_free_state();
            return ES_EXIT_FAIL;
        }
        cmd[0] = '\0';
        for (int i = arg_idx; i < argc; i++) {
            if (i > arg_idx) strcat(cmd, " ");
            strcat(cmd, argv[i]);
        }
        int status = es_exec_line(cmd);
        free(cmd);
        int code = g_es.should_exit ? g_es.exit_code : status;
        es_free_state();
        return code;
    }
    if (arg_idx < argc) {
        es_load_dirs();
        es_load_config();
        int status = es_exec_script(argv[arg_idx]);
        int code = g_es.should_exit ? g_es.exit_code : status;
        es_free_state();
        return code;
    }

    g_es.interactive = isatty(STDIN_FILENO);
    if (g_es.interactive) {
        setup_signals();
        struct termios t;
        if (tcgetattr(STDOUT_FILENO, &t) == 0) {
            t.c_oflag |= (unsigned)(OPOST | ONLCR);
            tcsetattr(STDOUT_FILENO, TCSADRAIN, &t);
        }
    }
    es_load_history();
    es_load_dirs();
    es_load_config();

    char line[ES_MAX_LINE];
    char prompt[ES_MAX_PATH];
    char rprompt[ES_MAX_PATH];

    while (!g_es.should_exit) {
        es_reap_jobs(1);
        if (g_es.interactive) {
            es_maybe_reload_config();
            es_build_prompt(prompt, sizeof(prompt));
            es_build_rprompt(rprompt, sizeof(rprompt));
            if (es_read_line(prompt, rprompt, line, sizeof(line)) < 0) {
                break;
            }
        } else {
            if (!fgets(line, sizeof(line), stdin)) {
                break;
            }
            size_t len = strlen(line);
            while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
                line[--len] = '\0';
            }
        }

        const char *p = line;
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (*p == '\0' || *p == '#') {
            continue;
        }
        if (g_es.interactive) {
            es_maybe_sync_history();
            es_history_add(line);
            es_save_history();
        }
        es_exec_line(line);
    }

    if (g_es.interactive && ES_HIST_SAVE_ON_EXIT) {
        es_maybe_sync_history();
        es_save_history();
        es_save_dirs();
    }
    int code = g_es.should_exit ? g_es.exit_code : g_es.last_status;
    es_free_state();
    return code;
}