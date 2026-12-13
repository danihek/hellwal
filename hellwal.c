/*  hellwal - MIT LICENSE
 *
 * changelog v1.0.5:
 *  - New and proper relative luminance calculations thanks to @mimvoid https://github.com/danihek/hellwal/pull/39
 *  - New template options (single color channel r/g/b) thanks to @mimvoid https://github.com/danihek/hellwal/pull/40
 *  - New `--check-contrast` flag thanks to @mimvoid https://github.com/danihek/hellwal/pull/37
 *  - New templates for gtk, Qt, kitty and micro thanks to @SakibShahariar https://github.com/danihek/hellwal/pull/28
 *  - New template for hellpaper
 *  - Fixed/better typos and README Grammar thanks to @mimvoid
 *  - Fixed handling for single delim characters thanks to @Alextibtab https://github.com/danihek/hellwal/pull/31
 *  - Addition to Homebrew thanks to @vaygr https://github.com/Homebrew/homebrew-core/pull/222859
 *  - Changed arguments to be stored in a bitfield, idea by @mimvoid, implemented by @danihek
 *
 * changelog v1.0.4:
 *  - added --version flag
 *  - added --skip-luminance-sort flag, it makes palette more similar to pywal, and less predictable. Some people may want that.
 *  - changed visuals of color blocks - they are 3 spaces wide, it's more visible now
 *  - added --preview and --preview-small cmdline argument
 *  - added alpha variable, you can set alpha by providing it right after keyword in templates (e.g. "%% color1.hex alpha=0.5%%") - requested in issues by @chinh4thepro
 *  - added --skip-term-colors - it skips setting colors(printing escape codes) to the terminals - requested in issues by @SherLock707
 *  - added new templates for zathuram mako, dwl and fuzzel thanks to @amolinae06
 *  - separeted color related functions from hellwal.c into its own header only library
 *
 *   I forgot to acknowledge v1.0.3:
 *  - thanks for fixing makefile and ivaild free usage: @MalcolmReed-ent
 *  - thanks for rofi template @Nashluffy
 *
 * changelog v1.0.3:
 *  - added --json (-j) mode - it prints colors in stdout in json format, README
 *  - fixed --help, I forgot to add some --cmdline args
 *  - new NEON MODE
 *  - added hellwm template
 *  - added fish template
 *  - changed: README typo
 *  - changed: Makefile - Fixed the order of compiler flags
 *  - changed: hellwal.c - Removed problematic free(pal) line
 *
 * changelog v1.0.2:
 *  - changed ~~arc4random()~~ to rand(), because it's not available on all platforms
 *  - changed rand() to ~~arc4random()~~
 *  - created palettes caching
 *  - added '--no-cache' cmd line argument
 *  - fixed applying addtional arguments for themes
 *
 * changelog v1.0.1:
 *  - fixed loading incorrect number of channels from image, this casued unmatched palette
 *  - added proper support for light mode
 *  - added --debug cmd line argument for more verbose output
 *  - added --dark-offset and --bright-offset cmd line arguments
 *  - added --inverted cmd line argument, it inverts color palette colors
 *  - added --color -c argument. Now we have 3 modes: dark, light and color
 *  - added --gray-scale argument to manipulate 'grayness' of color palette
 *  - added --static-background arg to set static background color
 *  - added --static-foreground arg to set static foreground color
 *
 * changelog v1.0.0:
 *  - first decent verision to release.
 *  - combined couple of ways into one for generating colorpalette
 *  - added bins to obtains more precise colors
 *  - fixed: half of palette is no more white randomly
 *  - get rid of unecessary functions
 *
 * ----------------------------------------------------------------------------------------------------
 *
 *  changelog v0.0.7:
 *  - improved colors, gen_palette() function is re-designed (again)
 *  - changed wallpaper gen_palette algorithm to median cut
 *  - fixed some templates
 *
 *  changelog v0.0.6:
 *  - improved colors, gen_palette() function is re-designed
 *  - added in ./assests example script how you can use hellwal
 *  - removed colors.sh
 *
 *  changelog v0.0.5:
 *  - fixed .hex, .rgb while using keyword like (background, foreground etc.)
 *  - themes adjustments
 *  - added rgb template
 *  - changed directories errors to warn, to allow to use same variable as path
 *
 *  changelog v0.0.4:
 *   - combined logging palletes into one
 *   - support for --random (pics random image or template from specified directory)
 *   - support for executing scripts after running hellwal
 *   - added terminal template, adjusted colors.sh
 *   - better --help
 *
 *  changelog v0.0.3:
 *   - removed TEMPLATE_ARG, OUTPUT_NAME_ARG - I've come to conclusion that it's useless.
 *   - changed how 'variables' are parsed. Now index of colors ex. "color|0|.hex" is depracated. Use "color0.hex" instead.
 *   - added support for static themes, for example you can add gruvbox, catppuccin etc.
 *   - added THEME_ARG, THEME_FOLDER_ARG
 *   - added keyword "wallpaper" for wallpaper path.
 *   - added example themes in ./themes folder
 *
 *  changelog v0.0.2:
 *   - actually working and better generated colorschemes
 *   - silent output: -q or --quiet
 *   - variable |w|, that recognized in templates returns IMAGE_ARG path
 *   - support for both light/dark mode
 *   - added more example templates
 */

#include <math.h>
#include <time.h>
#include <glob.h>
#include <fcntl.h>
#include <stdio.h>
#include <libgen.h>
#include <dirent.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#define STB_IMAGE_IMPLEMENTATION
#include "src/stb_image.h"

#define HELL_PARSER_IMPLEMENTATION
#include "src/hell_parser.h"

#define HELL_COLORS_IMPLEMENTATION
#include "src/hell_colors.h"

/***
 * MACROS
 ***/

/* just palette size */
#define PALETTE_SIZE 16
#define BINS 8

/* set default value for global char* variables */
#define SET_DEF(x, s) \
    if (x == NULL) \
        x = home_full_path(s); \
    else \
        x = home_full_path(x);

/* if verision is somehow not defined,
 * set verision to 69 */
#ifndef VERSION
#define VERSION "6.9.6"
#endif

/***
 * STRUCTURES
 ***/

/* IMG
 * 
 * image structure that contains all image data,
 * we need to create color palette
 */
typedef struct
{
    /* With 3 channels it goes from 0 -> size:
     * pixels[0] = Red;
     * pixels[1] = Green;
     * pixels[2] = Blue;
     * pixels[3] = Red;
     * .. And so on
     *
     * Also, we are using uint8_t instead of RGB structure
     * here, only because I dont know how to do it.
     */
    uint8_t *pixels; 
    size_t size; /* Size is width * height * channels(3) */

    unsigned width;
    unsigned height;
} IMG;

/* PALETTE
 *
 * stores all RGB colors and an alpha value */
typedef struct
{
    RGB colors[PALETTE_SIZE];
    float alpha;
} PALETTE;

/* TEMPLATE
 *
 * helps read and write and store processed buffer*/
typedef struct
{
    char *name;
    char *path;
    char *content;
} TEMPLATE;

/* COLOR_TYPES - helps to manage colors within the code */
enum COLOR_TYPES {
	HEX_t,
	RGB_t,
	PERCENT_t,
	NORM_t,
	R_t,
	G_t,
	B_t,
};
/***
 * GLOBAL VARIABLES
 ***/

/* these are being set in set_args() */
char HELLWAL_DELIM = '%';
char HELLWAL_DELIM_COUNT = 2;

// FLAGS

struct {
    /* image path, which will be used to create PALETTE */
    char *IMAGE;

    /*
     * quiet arg, if 0 you will get verbose output,
     * otherwise its going to print everthing normally 
     */
    uint8_t QUIET : 1;

    /* if used, it will skip
     * setting colors to terminals */
    uint8_t SKIP_TERM_COLORS : 1;

    /* if used, colors will not be sorted by luminance,
     * aka brightness, so colors are harder to control,
     * but some people may want it */
    uint8_t SKIP_LUMINANCE_SORTING : 1;

    /* darkmode, lightmode and colormode - darkmode is default */
    uint8_t DARK_MODE  : 1;
    uint8_t LIGHT_MODE : 1;
    uint8_t COLOR_MODE : 1;

    /* folder that contains templates */
    char *TEMPLATE_FOLDER;
    uint8_t DEFAULT_TEMPLATE_FOLDER : 1;

    /* 
     * output folder for generated templates,
     * default one is in ~/.cache/hellwal/
     */
    char *OUTPUT;

    /* ouputs json formatted colors to stdout,
     * without using templates.
     * https://www.reddit.com/r/unixporn/comments/1h9aawb/comment/m12o2og/
     */
    uint8_t JSON : 1;

    /* name of theme in ARGS.THEME_FOLDER,
     * or (in case was not found) path to file */
    char *THEME;
    uint16_t OVERRIDE_COLORS;
    float OVERRIDE_ALPHA;

    /* folder that contains static themes */
    char *THEME_FOLDER;

    /* pick random THING (image or theme) of provided folder path:
     *   - provide path to IMG using *ARGS.IMAGE
     *   - or *ARGS.THEME_FOLDER
     */
    uint8_t RANDOM : 1;

    /* enables more verbose output, to see what's going on */
    uint8_t DEBUG : 1;

    /* run script after successfull hellwal job, requires path */
    char *SCRIPT;

    /* do not cache palette, do not read cached palettes */
    uint8_t NO_CACHE : 1;
    uint8_t CLEAR_CACHE : 1;

    /* invert color palette colors */
    uint8_t INVERT : 1;

    /* neon-like color palette colors */
    uint8_t NEON_MODE : 1;

    /* Set Static Background colors */
    RGB *STATIC_BG;

    /* Opt-in wallpaper-derived background, computed before palette adjustments. */
    uint8_t DOMINANT_BACKGROUND : 1;
    RGB DOMINANT_BACKGROUND_COLOR;

    /* Set Static Foreground colors */
    RGB *STATIC_FG;

    /* make sure colors contrast well with the background */
    uint8_t CHECK_CONTRAST : 1;
    uint8_t COMFORT_MODE : 1;

    /* defines 'grayness' of colorpalette */
    float GRAY_SCALE;

    /* defines offsets to manipulate darkness and brightness */
    float BRIGHTNESS_OFFSET;
    float DARKNESS_OFFSET;
    float OFFSET_GLOBAL;
} ARGS = {
    .IMAGE = NULL,
    .QUIET = 0,
    .SKIP_TERM_COLORS = 0,
    .SKIP_LUMINANCE_SORTING = 0,
    .DARK_MODE = 0,
    .LIGHT_MODE = 0,
    .COLOR_MODE = 0,
    .TEMPLATE_FOLDER = NULL,
    .OUTPUT = NULL,
    .JSON = 0,
    .THEME = NULL,
    .THEME_FOLDER = NULL,
    .OVERRIDE_ALPHA = -1.0f,
    .RANDOM = 0,
    .DEBUG = 0,
    .SCRIPT = NULL,
    .NO_CACHE = 0,
    .INVERT = 0,
    .NEON_MODE = 0,
    .STATIC_BG = NULL,
    .STATIC_FG = NULL,
    .CHECK_CONTRAST = 0,
    .GRAY_SCALE = -1.0f,
    .BRIGHTNESS_OFFSET = -1.0f,
    .DARKNESS_OFFSET = -1.0f,
    .OFFSET_GLOBAL = 0.0f
};

/* default color template to save cached themes */
char *JSON_TEMPLATE = 
"{\n"
"  \"wallpaper\": \"%% wallpaper %%\",\n"
"  \"alpha\": \"%% alpha.percent %%\",\n"
"  \"special\": {\n"
"    \"background\": \"#%% background %%\",\n"
"    \"foreground\": \"#%% foreground %%\",\n"
"    \"cursor\": \"#%% cursor %%\",\n"
"    \"border\": \"#%% border %%\"\n"
"  },\n"
"  \"colors\": {\n"
"    \"color0\": \"#%% color0.hex %%\",\n"
"    \"color1\": \"#%% color1.hex %%\",\n"
"    \"color2\": \"#%% color2.hex %%\",\n"
"    \"color3\": \"#%% color3.hex %%\",\n"
"    \"color4\": \"#%% color4.hex %%\",\n"
"    \"color5\": \"#%% color5.hex %%\",\n"
"    \"color6\": \"#%% color6.hex %%\",\n"
"    \"color7\": \"#%% color7.hex %%\",\n"
"    \"color8\": \"#%% color8.hex %%\",\n"
"    \"color9\": \"#%% color9.hex %%\",\n"
"    \"color10\": \"#%% color10.hex %%\",\n"
"    \"color11\": \"#%% color11.hex %%\",\n"
"    \"color12\": \"#%% color12.hex %%\",\n"
"    \"color13\": \"#%% color13.hex %%\",\n"
"    \"color14\": \"#%% color14.hex %%\",\n"
"    \"color15\": \"#%% color15.hex %%\"\n"
"  }\n"
"}\n";

/*** 
 * FUNCTIONS DECLARATIONS
 ***/

/* args */
int set_args(int argc, char *argv[]);

/* utils */
float clamp_float(float value, float min, float max);

int is_between_01_float(const char *str);
int _compare_luminance_qsort(const void *a, const void *b);

char *rand_file(char *path);
char *home_full_path(const char* path);

int check_output_dir(const char *path);
char *join_path(const char *dir, const char *name);
void remove_whitespaces(char *str);
void run_script(const char *script);
void hellwal_usage(const char *name);
void remove_extra_whitespaces(char *str);

/* logging */
void eu(const char *format, ...);
void err(const char *format, ...);
void warn(const char *format, ...);
void log_c(const char *format, ...);

/* IMG */
IMG *img_load(char *filename);
static RGB dominant_background(const IMG *img);
void img_free(IMG *img);

/* color related stuff */
int hex_to_rgb(const char *hex, RGB *p);
int get_channel(RGB *colors, size_t start, size_t end, int channel);
int is_color_too_similar(RGB *palette, int num_colors, RGB new_color);

RGB apply_offsets(RGB c);
RGB apply_grayscale(RGB c);
RGB bin_to_color(int r_bin, int g_bin, int b_bin);
RGB average_color(IMG *img, size_t start, size_t end);

void print_color(RGB c);
void print_term_colors();
void print_term_colors_small();
void median_cut(RGB *colors, size_t *starts, size_t *ends, size_t *num_boxes, size_t target_boxes);

/* term, set for all active terminals ANSI escape codes */
void set_term_colors(PALETTE pal);

/* palettes */
PALETTE gen_palette(IMG *img);
PALETTE get_color_palette(PALETTE p);

int is_color_palette_var(char *name);
char *process_variable_alpha(char *color, char *value, enum COLOR_TYPES type);
char *palette_color(PALETTE pal, unsigned c, enum COLOR_TYPES type);
char *process_addtional_variables(char *color, char *right_token, enum COLOR_TYPES type);

void invert_palette(PALETTE *p);
void print_palette(PALETTE pal);
void reverse_palette(PALETTE *palette);
void palette_handle_neon_mode(PALETTE *p);
void palette_handle_dark_mode(PALETTE *p);
void palette_handle_light_mode(PALETTE *p);
void palette_handle_color_mode(PALETTE *p);
void apply_addtional_arguments(PALETTE *p);
void sort_palette_by_luminance(PALETTE *palette);
void check_palette_contrast(PALETTE *palette);

/* templates */
char *load_file(char *filename);
void process_templating(PALETTE pal);
size_t template_write(TEMPLATE *t, char *dir);
enum COLOR_TYPES parse_color_type(const char *str);
void process_template(TEMPLATE *t, PALETTE pal);
TEMPLATE **get_template_structure_dir(const char *dir_path, size_t *_size);

/* themes */
char *load_theme(char *themename);
PALETTE process_themeing(char *theme);
int process_theme(char *t, PALETTE *pal);

#include "src/comfort_palette.h"
#include "src/palette_cache.h"

/*** 
 * FUNCTIONS DECLARATIONS
 ***/

/* prints usage to stdout */
void hellwal_usage(const char *name)
{
    printf("Usage:\n");
    printf("  %s -i <image> [OPTIONS]\n\n", name);
    printf("Options:\n");
    printf("  -i, --image <image>                Set image file\n");
    printf("  -d, --dark                         Set dark mode (default)\n");
    printf("  -l, --light                        Set light mode\n");
    printf("  -c, --color                        Enable colorized mode (experimental)\n");
    printf("  -v, --invert                       Invert colors in the palette\n");
    printf("  -m, --neon-mode                    Enhance colors for a neon effect\n");
    printf("  -r, --random                       Pick random image or theme\n");
    printf("  -q, --quiet                        Suppress output\n");
    printf("  -j, --json                         Prints colors to stdout in json format, it's skipping templates\n");
    printf("  -s, --script             <script>  Execute script after running hellwal\n");
    printf("  -f, --template-folder    <dir>     Set folder containing templates\n");
    printf("  -o, --output             <dir>     Set output folder for generated templates\n");
    printf("  -t, --theme              <file>    Set theme file or name\n");
    printf("  --override-colors        <list>    Replace selected theme slots with image colors\n");
    printf("  -a, --alpha              <value>   Override default alpha value\n");
    printf("  -k, --theme-folder       <dir>     Set folder containing themes\n");
    printf("  -g, --gray-scale         <value>   Apply grayscale filter   (0-1) (float)\n");
    printf("  -n, --dark-offset        <value>   Adjust darkness offset   (0-1) (float)\n");
    printf("  -b, --bright-offset      <value>   Adjust brightness offset (0-1) (float)\n");
    printf("  --check-contrast                   Ensure colors are readable against the background\n");
    printf("  --comfort-mode                     Use perceptual image colors with final contrast targets\n");
    printf("  --preview                          Preview current terminal colorscheme\n");
    printf("  --preview-small                    Preview current terminal colorscheme - small factor\n");
    printf("  --debug                            Enable debug mode\n");
    printf("  --version                          Print version and exit\n");
    printf("  --clear-cache                      Clear cached palettes and report reclaimed space\n");
    printf("  --no-cache                         Disable caching\n");
    printf("  --skip-term-colors                 Skip setting colors to the terminal\n");
    printf("  --skip-luminance-sort              Skip sorting colors before applying\n");
    printf("  --static-background \"#hex\"         Set static background color\n");
    printf("  --dominant-background              Use wallpaper's dominant color for dark-mode background\n");
    printf("  --static-foreground \"#hex\"         Set static foreground color\n");
    printf("  -h, --help                         Display this help and exit\n\n");
    printf("Defaults:\n");
    printf("  Template folder: ~/.config/hellwal/templates\n");
    printf("  Theme folder: ~/.config/hellwal/themes\n");
    printf("  Output folder: ~/.cache/hellwal/\n\n");
}

/* Parse an explicit list so image/theme combinations cannot silently replace colors. */
static uint16_t parse_override_colors(const char *list)
{
    uint16_t mask = 0;
    const char *start = list;
    for (;;)
    {
        const char *end = strchr(start, ',');
        const char *next = end ? end + 1 : NULL;
        if (!end) end = start + strlen(start);
        while (start < end && strchr(" \t\r\n", *start)) start++;
        while (end > start && strchr(" \t\r\n", end[-1])) end--;
        size_t len = (size_t)(end - start);
        char name[32];
        if (len == 0 || len >= sizeof(name))
            err("Invalid --override-colors list: %s", list);
        memcpy(name, start, len);
        name[len] = '\0';
        int index = -1;
        if (!strcmp(name, "background")) index = 0;
        else if (!strcmp(name, "foreground") || !strcmp(name, "cursor") || !strcmp(name, "border"))
            index = PALETTE_SIZE - 1;
        else
        {
            for (int i = 0; i < PALETTE_SIZE; i++)
            {
                char candidate[32];
                snprintf(candidate, sizeof(candidate), "color%d", i);
                if (!strcmp(name, candidate)) { index = i; break; }
            }
        }
        if (index == -1) err("Invalid --override-colors selector: %s", name);
        mask |= (uint16_t)(1u << index);
        if (!next) return mask;
        start = next;
    }
}

/* set given arguments */
int set_args(int argc, char *argv[])
{
    int j = 0; /* 'int i' from for loop counter to track incomplete option error */

    for (int i = 1; i < argc; i++)
    {
        j = i;

        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
        {
            hellwal_usage(argv[0]);
            exit(EXIT_SUCCESS);
        }
        else if ((strcmp(argv[i], "--image") == 0 || strcmp(argv[i], "-i") == 0))
        {
            if (i + 1 < argc)
	            ARGS.IMAGE = realpath(argv[++i], NULL);
            else {
                argc = -1;
            }
        }
        else if (strcmp(argv[i], "--version") == 0)
        {
            printf("%s\n",VERSION);
            exit(EXIT_SUCCESS);
        }
        else if ((strcmp(argv[i], "--dark") == 0 || strcmp(argv[i], "-d") == 0))
        {
            ARGS.DARK_MODE = 1;
        }
        else if ((strcmp(argv[i], "--light") == 0 || strcmp(argv[i], "-l") == 0))
        {
            ARGS.LIGHT_MODE = 1;
        }
        else if ((strcmp(argv[i], "--color") == 0 || strcmp(argv[i], "-c") == 0))
        {
            ARGS.COLOR_MODE = 1;
        }
        else if ((strcmp(argv[i], "--invert") == 0 || strcmp(argv[i], "-v") == 0))
        {
            ARGS.INVERT = 1;
        }
        else if ((strcmp(argv[i], "--neon-mode") == 0 || strcmp(argv[i], "-m") == 0))
        {
            ARGS.NEON_MODE = 1;
        }
        else if (strcmp(argv[i], "--comfort-mode") == 0)
        {
            ARGS.COMFORT_MODE = 1;
        }
        else if (strcmp(argv[i], "--check-contrast") == 0)
        {
            ARGS.CHECK_CONTRAST = 1;
        }
        else if ((strcmp(argv[i], "--random") == 0 || strcmp(argv[i], "-r") == 0))
        {
            ARGS.RANDOM = 1;
        }
        else if ((strcmp(argv[i], "--json") == 0 || strcmp(argv[i], "-j") == 0))
        {
            ARGS.JSON = 1;
            ARGS.QUIET = 1;
        }
        else if ((strcmp(argv[i], "--quiet") == 0 || strcmp(argv[i], "-q") == 0))
        {
            ARGS.QUIET = 1;
        }
        else if (strcmp(argv[i], "--skip-term-colors") == 0)
        {
            ARGS.SKIP_TERM_COLORS = 1;
        }
        else if (strcmp(argv[i], "--skip-luminance-sort") == 0)
        {
            ARGS.SKIP_LUMINANCE_SORTING = 1;
        }
        else if (strcmp(argv[i], "--debug") == 0)
        {
            ARGS.DEBUG = 1;
        }
        else if (strcmp(argv[i], "--preview") == 0)
        {
            print_term_colors();
            exit(EXIT_SUCCESS);
        }
        else if (strcmp(argv[i], "--preview-small") == 0)
        {
            print_term_colors_small();
            exit(EXIT_SUCCESS);
        }
        else if (strcmp(argv[i], "--clear-cache") == 0)
            ARGS.CLEAR_CACHE = 1;
        else if (strcmp(argv[i], "--no-cache") == 0)
        {
            ARGS.NO_CACHE = 1;
        }
        else if ((strcmp(argv[i], "--template-folder") == 0 || strcmp(argv[i], "-f") == 0))
        {
            if (i + 1 < argc)
                ARGS.TEMPLATE_FOLDER = argv[++i];
            else {
                argc = -1;
            }
        }
        else if ((strcmp(argv[i], "--output") == 0 || strcmp(argv[i], "-o") == 0))
        {
            if (i + 1 < argc)
                ARGS.OUTPUT = argv[++i];
            else {
                argc = -1;
            }
        }
        else if ((strcmp(argv[i], "--theme") == 0 || strcmp(argv[i], "-t") == 0))
        {
            if (i + 1 < argc)
                ARGS.THEME = argv[++i];
            else {
                argc = -1;
            }
        }
        else if ((strcmp(argv[i], "--theme-folder") == 0 || strcmp(argv[i], "-k") == 0))
        {
            if (i + 1 < argc)
                ARGS.THEME_FOLDER = argv[++i];
            else {
                argc = -1;
            }
        }
        else if ((strcmp(argv[i], "--script") == 0 || strcmp(argv[i], "-s") == 0))
        {
            if (i + 1 < argc)
                ARGS.SCRIPT = argv[++i];
            else
                argc = -1;
        }
        else if ((strcmp(argv[i], "--dark-offset") == 0 || strcmp(argv[i], "-n") == 0))
        {
            if (i + 1 < argc)
            {
                if (is_between_01_float(argv[++i]))
                    ARGS.DARKNESS_OFFSET = strtod(argv[i], NULL);
                else
                    warn("Dark offset value have to be floating point number between 0-1!, skipping argument.");
            }
            else
                argc = -1;
        }
        else if ((strcmp(argv[i], "--bright-offset") == 0 || strcmp(argv[i], "-b") == 0))
        {
            if (i + 1 < argc)
            {
                if (is_between_01_float(argv[++i]))
                    ARGS.BRIGHTNESS_OFFSET = strtod(argv[i], NULL);
                else
                    warn("Bright offset value have to be floating point number between 0-1!, skipping argument.");
            }
            else
                argc = -1;
        }
        else if ((strcmp(argv[i], "--alpha") == 0 || strcmp(argv[i], "-a") == 0))
        {
            if (i + 1 < argc)
            {
	            char *end;
	            int num = strtol(argv[++i], &end, 10);
	            if (*end == '\0' && num <= 100 && num >= 0)
		            ARGS.OVERRIDE_ALPHA = strtol(argv[i], NULL, 10) / 100.0F;
	            else
		            warn("Alpha value must be an integer between 0 and 100! Skipping argument.");
            }
        }
        else if ((strcmp(argv[i], "--gray-scale") == 0 || strcmp(argv[i], "-g") == 0))
        {
            if (i + 1 < argc)
            {
                if (is_between_01_float(argv[++i]))
                    ARGS.GRAY_SCALE = strtod(argv[i], NULL);
                else
                    warn("Grayscale value have to be floating point number between 0-1!, skipping argument.");
            }
            else
                argc = -1;
        }
        else if (strcmp(argv[i], "--override-colors") == 0)
        {
            if (i + 1 < argc)
                ARGS.OVERRIDE_COLORS |= parse_override_colors(argv[++i]);
            else
                argc = -1;
        }
        else if (strcmp(argv[i], "--dominant-background") == 0)
        {
            ARGS.DOMINANT_BACKGROUND = 1;
        }
        else if (strcmp(argv[i], "--static-background") == 0)
        {
            if (i + 1 < argc)
            {
                ARGS.STATIC_BG = calloc(1, sizeof(RGB));
                if (!hex_to_rgb(argv[++i], ARGS.STATIC_BG))
                {
                    free(ARGS.STATIC_BG);
                    err("Failed to parse static background: %s", argv[i-1]);
                }
            }
            else
            {
                argc = -1;
            }
        }
        else if (strcmp(argv[i], "--static-foreground") == 0)
        {
            if (i + 1 < argc)
            {
                ARGS.STATIC_FG = calloc(1, sizeof(RGB));
                if (!hex_to_rgb(argv[++i], ARGS.STATIC_FG))
                {
                    free(ARGS.STATIC_FG);
                    err("Failed to parse static foreground: %s", argv[i-1]);
                }
            }
            else
            {
                argc = -1;
            }
        }
        else {
            eu("Unknown option: %s", argv[i]);
        }
    }

    if (argc == -1)
        err("Incomplete option: %s", argv[j]);

    SET_DEF(ARGS.OUTPUT, "~/.cache/hellwal/");
    if (ARGS.CLEAR_CACHE) return 0;

    /* handle needed arguments and warns - idk how to do this the other way */
    if (ARGS.RANDOM != 0 && (ARGS.THEME_FOLDER == NULL && ARGS.IMAGE == NULL))
        err("you have to specify --image to provide image folder or --theme-folder to use RANDOM");

    if (ARGS.IMAGE == NULL && ARGS.THEME == NULL && ((ARGS.THEME_FOLDER == NULL || ARGS.TEMPLATE_FOLDER == NULL) && ARGS.RANDOM == 0))
        err("You have to provide image file or theme!:  --image,  --theme, \n\t");

    if (ARGS.OVERRIDE_COLORS && (ARGS.IMAGE == NULL || ARGS.THEME == NULL))
        err("--override-colors requires both --image and --theme");

    if (!ARGS.OVERRIDE_COLORS && (ARGS.THEME != NULL || ARGS.THEME_FOLDER != NULL) && ARGS.IMAGE != NULL)
    {
        if (ARGS.THEME_FOLDER != NULL)
            err("you cannot use both --image and --theme-folder");
        else
            err("you cannot use both --image and --theme");
    }

    if (ARGS.RANDOM != 0 && ARGS.THEME != NULL && !ARGS.OVERRIDE_COLORS)
        warn("specified theme is not used: \"%s\"", ARGS.THEME);

    if (ARGS.THEME == NULL && ARGS.THEME_FOLDER != NULL && ARGS.RANDOM == 0)
        warn("specified theme folder is not used: \"%s\", you also have to provide --theme", ARGS.THEME_FOLDER);

    /* if RANDOM, get file */
    if (ARGS.RANDOM != 0)
    {
        if (ARGS.IMAGE != NULL)
            ARGS.IMAGE = rand_file(ARGS.IMAGE);
        else
            ARGS.THEME = rand_file(ARGS.THEME_FOLDER);
    }

    if (ARGS.COMFORT_MODE && ARGS.IMAGE == NULL)
        err("--comfort-mode requires an image; use --override-colors to merge with a theme");

    if (!ARGS.COMFORT_MODE && ARGS.DOMINANT_BACKGROUND &&
        (ARGS.IMAGE == NULL || ARGS.THEME != NULL || ARGS.LIGHT_MODE || ARGS.COLOR_MODE))
        err("--dominant-background requires an image in dark/default mode; it cannot be used with themes, --light or --color");

    /* set offset values - you can provide both, but they will interfier with each other */
    if (ARGS.DARKNESS_OFFSET != -1)
        ARGS.OFFSET_GLOBAL -= ARGS.DARKNESS_OFFSET;
    if (ARGS.BRIGHTNESS_OFFSET != -1)
        ARGS.OFFSET_GLOBAL += ARGS.BRIGHTNESS_OFFSET;

    /* If not specified, set default ones */
    SET_DEF(ARGS.THEME_FOLDER , "~/.config/hellwal/themes");
    ARGS.DEFAULT_TEMPLATE_FOLDER = ARGS.TEMPLATE_FOLDER == NULL;
    SET_DEF(ARGS.TEMPLATE_FOLDER, "~/.config/hellwal/templates");

    return 0;
}

// prints current terminal colors
void print_term_colors()
{
    for (int i = 0; i < PALETTE_SIZE; i++)
    {
        // set foreground color
        printf("\033[38;5;%dm", i);
        printf(" FG %2d ", i);

        // reset and set background color
        printf("\033[0m");
        printf("\033[48;5;%dm", i);
        printf(" BG %2d ", i);

        // reset again
        printf("\033[0m\n");
    }
    printf("\n");

    print_term_colors_small();

    // reset at the end
    printf("\033[0m\n");
}

void print_term_colors_small()
{
    for (int i=0; i<PALETTE_SIZE; i++)
    {
        if (i == PALETTE_SIZE/2)
            printf("\n");

        //printf("\033[38;5;%dm", i); // if you want to set foreground color
        printf("\033[48;5;%dm", i);   // if you want to set background color
        printf("   ");                // two spaces as a "block" of a color
    }
    // reset at the end
    printf("\033[0m\n");
}

/* Writes color as block to stdout - it does not perform new line by itself */
void print_color(RGB col)
{
    if (ARGS.QUIET != 0)
        return;

    char *color_block = "   ";                  // color_block is 3 spaces wide
                                                // color_block + ↓↓↓↓↓↓
    /* Write color from as colored block */
    fprintf(stdout, "\x1b[48;2;%d;%d;%dm%s\033[0m", col.R, col.G, col.B, color_block);
}

/* 
 * prints to stderr formatted output and exits with EXIT_FAILURE,
 * also prints hellwal_usage()
 */
void eu(const char *format, ...)
{
    fprintf(stderr, "\033[91m[ERROR]: ");

    va_list ap;
    va_start(ap, format);
    vfprintf(stderr, format, ap);
    va_end(ap);

    fprintf(stderr, "\033[0m\n");

    hellwal_usage("hellwal");

    exit(EXIT_FAILURE);
}

/* prints to stderr formatted output and exits with EXIT_FAILURE */
void err(const char *format, ...)
{
    /*
     * ignores ARGS.QUIET
     *
     if (ARGS.QUIET != 0)
     return;
     */

    va_list ap;
    va_start(ap, format);

    fprintf(stderr, "\033[91m[ERROR]: ");
    vfprintf(stderr, format, ap);
    fprintf(stderr, "\033[0m");

    va_end(ap);
    fprintf(stderr, "\n");

    exit(EXIT_FAILURE);
}

/* prints to stderr formatted output, but not exits */
void warn(const char *format, ...)
{
    if (ARGS.QUIET != 0 && !ARGS.COMFORT_MODE)
        return;

    va_list ap;
    va_start(ap, format);
    fprintf(stderr, "\033[93m[WARN]: ");

    vfprintf(stderr, format, ap);
    fprintf(stderr, "\033[0m");
    va_end(ap);
    fprintf(stderr, "\n");
}

/* prints formatted output to stdout with colors */
void log_c(const char *format, ...)
{
    if (ARGS.QUIET != 0)
        return;

    va_list ap;
    va_start(ap, format);

    const char *default_color = "\033[96m";

    fprintf(stdout, "%s[INFO]: ", default_color);

    vfprintf(stdout, format, ap);
    fprintf(stdout, "\033[0m");

    va_end(ap);
    fprintf(stdout, "\n");
}

/* get full path from '~/' or other relative paths */
char* home_full_path(const char* path)
{
    if (path[0] == '~')
    {
        const char* home = getenv("HOME");
        if (home)
        {
            char* full_path = malloc(strlen(home) + strlen(path) + 1);
            if (full_path)
            {
                sprintf(full_path, "%s%s", home, path + 1);
                return full_path;
            }
        }
    }
    return strdup(path);
}

/* Join a directory and filename with one separator. */
char *join_path(const char *dir, const char *name)
{
    size_t len = strlen(dir);
    while (len > 0 && dir[len - 1] == '/') len--;
    size_t separator = dir[0] != '\0';
    char *path = malloc(len + separator + strlen(name) + 1);
    if (path == NULL) err("Failed to allocate memory for path");
    memcpy(path, dir, len);
    if (separator) path[len++] = '/';
    strcpy(path + len, name);
    return path;
}

/* Create missing parents without changing existing directory permissions. */
int check_output_dir(const char *path)
{
    if (path == NULL || path[0] == '\0')
    {
        warn("Cannot create directory: empty path");
        return 0;
    }
    char *copy = strdup(path);
    if (copy == NULL) err("Failed to allocate memory for directory path");
    for (char *p = copy + 1; ; p++)
    {
        if (*p != '/' && *p != '\0') continue;
        char saved = *p;
        *p = '\0';
        struct stat st;
        int error = 0;
        if (stat(copy, &st) == 0)
        {
            if (!S_ISDIR(st.st_mode)) error = ENOTDIR;
        }
        else if (errno != ENOENT)
            error = errno;
        else if (mkdir(copy, 0700) == -1)
        {
            error = errno;
            if (error == EEXIST && stat(copy, &st) == 0 && S_ISDIR(st.st_mode))
                error = 0;
        }
        if (error)
        {
            warn("Cannot create directory: %s: %s", copy, strerror(error));
            free(copy);
            return 0;
        }
        *p = saved;
        if (saved == '\0') break;
    }
    free(copy);
    return 1;
}

/* run script from given path */
void run_script(const char *script)
{
    if (script == NULL)
        return;

    log_c("Starting script: %s", script);
    size_t exit_code = system(script);
    if (exit_code == 0)
        log_c("Script \"%s\" exited with code: %d", script, exit_code);
    else
        err("Script \"%s\" exited with code: %d", script, exit_code);
}


/* avoid exceeding max value for float */
float clamp_float(float value, float min, float max)
{
    return value < min ? min : (value > max ? max : value);
}

/* get random file from given path */
char *rand_file(char *path)
{
    DIR *dir = opendir(path);
    if (dir == NULL)
        err("Cannot access directory %s: ", path);

    struct dirent *entry;
    char **files = NULL;
    size_t count = 0;

    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG)
        {
            files = realloc(files, sizeof(char *) * (count + 1));
            if (files == NULL)
            {
                perror("Memory allocation failed");
                closedir(dir);
                return NULL;
            }
            files[count++] = strdup(entry->d_name);
        }
    }
    closedir(dir);

    if (count == 0) {
        free(files);
        err("No files found in directory: %s\n", path);
    }

    srand((unsigned int)(time(NULL) ^ getpid()));
    size_t r_idx = rand() % count;
    char *choosen = calloc(1, strlen(path) + strlen(files[r_idx]) + 2);
    sprintf(choosen, "%s/%s", path, strdup(files[r_idx]));

    for (size_t i = 0; i < count; i++)
        free(files[i]);
    free(files);

    return choosen;
}

/* removes whitespaces from buffer */
void remove_whitespaces(char *str)
{
    if (!str) return;

    char *read = str;
    char *write = str;

    while (*read) {
        if (*read != ' ' && *read != '\t' && *read != '\n' && *read != '\r') {
            *write++ = *read;
        }
        read++;
    }
    *write = '\0';
}

/* make sure that buffer does not
 * start or ends with space, and
 * only occurs once between characters
 */
void remove_extra_whitespaces(char *str)
{
    int read = 0, write = 0;
    int space_found = 0;
    
    while (str[read] == ' ' || str[read] == '\t' || str[read] == '\n' || str[read] == '\r') read++;
    
    while (str[read])
    {
        if (str[read] == ' ' || str[read] == '\t' || str[read] == '\n' || str[read] == '\r')
        {
            if (!space_found)
            {
                str[write++] = ' ';
                space_found = 1;
            }
        }
        else
        {
            str[write++] = str[read];
            space_found = 0;
        }
        read++;
    }
    
    if (write > 0 && str[write - 1] == ' ')
    {
        write--;
    }
    
    str[write] = '\0';
}

int is_between_01_float(const char *str)
{
    char *end;
    double number = strtod(str, &end);

    if (*end != '\0')
        return 0;

    return (number >= 0.0 && number <= 1.0);
}

int _compare_luminance_qsort(const void *a, const void *b)
{
    RGB *color_a = (RGB *)a;
    RGB *color_b = (RGB *)b;

    if (color_a == NULL || color_b == NULL) return 1;

    return compare_luminance(*color_a, *color_b);
}

/* sort palette by luminance to spread out colors */
void sort_palette_by_luminance(PALETTE *palette)
{
    if (ARGS.SKIP_LUMINANCE_SORTING != 0) return;

    qsort(palette->colors, PALETTE_SIZE/2, sizeof(RGB), _compare_luminance_qsort);
}

/* function to reverse the palette, used when light mode is specified */
void reverse_palette(PALETTE *palette)
{
    for (int i = 0; i < PALETTE_SIZE / 2; i++)
    {
        RGB temp = palette->colors[i];

        palette->colors[i] = palette->colors[PALETTE_SIZE - 1 - i];
        palette->colors[PALETTE_SIZE - 1 - i] = temp;
    }
}

/* Get channel */
int get_channel(RGB *colors, size_t start, size_t end, int channel)
{
    uint8_t min = 255, max = 0;
    for (size_t i = start; i < end; i++)
    {
        uint8_t value = ((uint8_t *)&colors[i])[channel];
        if (value < min) min = value;
        if (value > max) max = value;
    }
    return max - min;
}

/* ensure that new color is not too similar to existing colors in the palette */
int is_color_too_similar(RGB *palette, int num_colors, RGB new_color)
{
    for (int i = 0; i < num_colors; i++)
    {
        if (calculate_color_distance(palette[i], new_color) < 35)
            return 1;  // Color is too similar
    }
    return 0;
}

/* calculate the average color of a given pixel range in an image */
RGB average_color(IMG *img, size_t start, size_t end) 
{
    long sum_r = 0, sum_g = 0, sum_b = 0;
    size_t count = end - start;
    if (count <= 0) count++;

    for (size_t i = start; i < end; i++)
    {
        sum_r += img->pixels[i * 3];
        sum_g += img->pixels[i * 3 + 1];
        sum_b += img->pixels[i * 3 + 2];
    }

    return clamp_rgb(
    (RGB)
    {
        .R = (int)(sum_r / count),
        .G = (int)(sum_g / count),
        .B = (int)(sum_b / count)
    });
}

/* convert bin indices to an rgb color */
RGB bin_to_color(int r_bin, int g_bin, int b_bin)
{
    return clamp_rgb(
    (RGB)
    {
        .R = r_bin * (256 / BINS),
        .G = g_bin * (256 / BINS),
        .B = b_bin * (256 / BINS)
    });
}

void invert_palette(PALETTE *p)
{
    if (p == NULL)
        return;

    for (int i = 0; i < PALETTE_SIZE; i++)
    {
        p->colors[i].R = 255 - p->colors[i].R;
        p->colors[i].G = 255 - p->colors[i].G;
        p->colors[i].B = 255 - p->colors[i].B;
    }
}

RGB apply_grayscale(RGB c)
{
    return saturate_color(c, ARGS.GRAY_SCALE);
}

/* if user provided OFFSET value, apply it to color */
RGB apply_offsets(RGB c)
{
    if (ARGS.OFFSET_GLOBAL == 0)
        return c;

    if (ARGS.OFFSET_GLOBAL < 0)
        c = darken_color(c, -1 * ARGS.OFFSET_GLOBAL);
    else if (ARGS.OFFSET_GLOBAL > 0)
        c = lighten_color(c, 0.25f + ARGS.OFFSET_GLOBAL);

    return c;
}

/* part of median algo */
size_t partition_colors(RGB *colors, size_t start, size_t end, int channel, uint8_t pivot)
{
    size_t left = start, right = end - 1;
    while (left <= right)
    {
        while (((uint8_t *)&colors[left])[channel] <= pivot && left < end) left++;
        while (((uint8_t *)&colors[right])[channel] > pivot && right > start) right--;
        if (left < right)
        {
            RGB temp = colors[left];
            colors[left] = colors[right];
            colors[right] = temp;
        }
    }
    return left;
}

/* perform median cut to partition the color space */
void median_cut(RGB *colors, size_t *starts, size_t *ends, size_t *num_boxes, size_t target_boxes) 
{
    while (*num_boxes < target_boxes)
    {
        size_t largest_segment_index = 0;
        int largest_range = 0;

        for (size_t i = 0; i < *num_boxes; i++)
        {
            size_t start = starts[i];
            size_t end = ends[i];
            int range_r = get_channel(colors, start, end, 0);
            int range_g = get_channel(colors, start, end, 1);
            int range_b = get_channel(colors, start, end, 2);
            int max_range = fmax(range_r, fmax(range_g, range_b));
            if (max_range > largest_range) {
                largest_range = max_range;
                largest_segment_index = i;
            }
        }

        size_t start = starts[largest_segment_index];
        size_t end = ends[largest_segment_index];
        int channel = (largest_range == get_channel(colors, start, end, 0)) ? 0 :
                      (largest_range == get_channel(colors, start, end, 1)) ? 1 : 2;

        size_t mid = (end - start) / 2;
        uint8_t pivot = ((uint8_t *)&colors[start + mid])[channel];

        size_t median = partition_colors(colors, start, end, channel, pivot);

        // Update the segments
        starts[largest_segment_index] = start;
        ends[largest_segment_index] = median;
        starts[*num_boxes] = median;
        ends[*num_boxes] = end;
        (*num_boxes)++;
    }
}

/* Compares every color in the palette against the background and checks their
 * contrast ratio. If it is too low, increases the contrast by lightening or darkening
 * the colors until the contrast ratio is met.
 *
 * Based heavily on wallust's contrast checking implementation.
 */
void check_palette_contrast(PALETTE *palette)
{
    if (palette == NULL)
        return;

    RGB *const bg = &palette->colors[0];
    RGB *const fg = &palette->colors[PALETTE_SIZE - 1];

    uint8_t dark_bg = wcag_calculate_luminance(*bg) <= wcag_calculate_luminance(*fg);
    uint8_t changed_bg = 0;

    int i = 0;

    /* Ensure contrast between the foreground and background */
    if (ARGS.STATIC_BG == NULL || ARGS.STATIC_FG == NULL)
    {
        while (!meets_min_text_contrast(*fg, *bg) && i < 10)
        {
            if (ARGS.STATIC_BG == NULL)
            {
                *bg = dark_bg ? darken_color(*bg, 0.15) : lighten_color(*bg, 0.15);
                changed_bg = 1;
            }

            if (ARGS.STATIC_FG == NULL)
                *fg = dark_bg ? lighten_color(*fg, 0.15) : darken_color(*fg, 0.15);

            i++;
        }
    }

    /* Ensure contrast for all other colors */
    for (int j = 1; j < PALETTE_SIZE - 1; j++)
    {
        RGB *const color = &palette->colors[j];
        i = 0;

        while (!meets_min_text_contrast(*color, *bg) && i < 5)
        {
            if (ARGS.STATIC_BG == NULL && !changed_bg)
            {
                *bg = dark_bg ? darken_color(*bg, 0.15) : lighten_color(*bg, 0.15);
                changed_bg = 1;
            }

            *color = dark_bg ? lighten_color(*color, 0.05f) : darken_color(*color, 0.05f);
            i++;
        }
    }
}

/* Extraction is uncached here; the shared cache stores finished palettes. */
static PALETTE load_image_palette(void)
{
    if (ARGS.COMFORT_MODE) return comfort_image_palette();
    IMG *img = img_load(ARGS.IMAGE);
    if (ARGS.DOMINANT_BACKGROUND && ARGS.STATIC_BG == NULL)
        ARGS.DOMINANT_BACKGROUND_COLOR = dominant_background(img);
    PALETTE p = gen_palette(img);
    img_free(img);
    return p;
}

static void prepare_image_palette(PALETTE *p)
{
    sort_palette_by_luminance(p);
    for (int i = PALETTE_SIZE / 2; i < PALETTE_SIZE; i++)
        p->colors[i] = lighten_color(p->colors[i - PALETTE_SIZE / 2], 0.25f);
}

PALETTE get_color_palette(PALETTE p)
{
    if (ARGS.THEME)
    {
        p = process_themeing(ARGS.THEME);
        if (ARGS.OVERRIDE_COLORS)
        {
            PALETTE image = load_image_palette();
            if (!ARGS.COMFORT_MODE) prepare_image_palette(&image);
            for (unsigned i = 0; i < PALETTE_SIZE; i++)
                if (ARGS.OVERRIDE_COLORS & (1u << i)) p.colors[i] = image.colors[i];
        }
    }
    else
        p = load_image_palette();
    return p;
}

void apply_addtional_arguments(PALETTE *p)
{
    if (ARGS.COMFORT_MODE) { comfort_apply(p); return; }
    if (!ARGS.THEME)
        prepare_image_palette(p);

    if (ARGS.OVERRIDE_ALPHA != -1.0f) p->alpha = ARGS.OVERRIDE_ALPHA;

    /* Handle dark/light or color mode */
    if (!ARGS.THEME && (ARGS.LIGHT_MODE == 0 && ARGS.COLOR_MODE == 0 && ARGS.DARK_MODE == 0))
        ARGS.DARK_MODE = 1;
    
    if (ARGS.NEON_MODE != 0)
        palette_handle_neon_mode(p);
    if (ARGS.DARK_MODE  != 0)
        palette_handle_dark_mode(p);
    if (ARGS.LIGHT_MODE != 0)
        palette_handle_light_mode(p);
    if (ARGS.COLOR_MODE != 0)
        palette_handle_color_mode(p);

    if (ARGS.DOMINANT_BACKGROUND && ARGS.STATIC_BG == NULL)
        p->colors[0] = ARGS.DOMINANT_BACKGROUND_COLOR;

    /* invert palette, if ARGS.INVERT */
    if (ARGS.INVERT != 0)
        invert_palette(p);

    if (ARGS.OFFSET_GLOBAL != 0 || ARGS.GRAY_SCALE != -1)
    {
        for (int i = 0; i < PALETTE_SIZE; i++)
        {
            /* apply offsets */
            if (ARGS.OFFSET_GLOBAL != 0)
                p->colors[i] = apply_offsets(p->colors[i]);

            /* apply grayscale value */
            if (ARGS.GRAY_SCALE != -1)
                p->colors[i] = apply_grayscale(p->colors[i]);
        }
    }

    if (ARGS.STATIC_BG != NULL)
        p->colors[0] = *ARGS.STATIC_BG;
    if (ARGS.STATIC_FG != NULL)
        p->colors[PALETTE_SIZE-1] = *ARGS.STATIC_FG;

    if (ARGS.CHECK_CONTRAST != 0)
        check_palette_contrast(p);
}

void palette_handle_color_mode(PALETTE *p)
{
    if (p == NULL)
        return;

    RGB temp_color_0  = darken_color(p->colors[0], 0.1);
    RGB temp_color_7  = lighten_color(p->colors[14], 0.2);
    RGB temp_color_14 = darken_color(p->colors[7], 0.3);
    RGB temp_color_15 = lighten_color(p->colors[15], 0.5);

    p->colors[0] = temp_color_7;
    p->colors[7] = temp_color_0;
    p->colors[14] = temp_color_15;
    p->colors[15] = temp_color_14;
}

void palette_handle_light_mode(PALETTE *p)
{
    if (p == NULL)
        return;

    RGB temp_color_0 =  blend_with_brightness(saturate_color(lighten_color(p->colors[15], 0.6), 0.6), p->colors[5], 0.2f);
    RGB temp_color_7 =  darken_color(p->colors[7], 0.5);
    RGB temp_color_13 = lighten_color(p->colors[13], 0.6);
    RGB temp_color_14 = darken_color(p->colors[14], 0.5);
    RGB temp_color_15 = lighten_color(p->colors[0], 0.4);

    reverse_palette(p);

    p->colors[0] = temp_color_0;
    p->colors[7] = temp_color_7;
    p->colors[13] = temp_color_13;
    p->colors[14] = temp_color_14;
    p->colors[15] = temp_color_15;
}

void palette_handle_dark_mode(PALETTE *p)
{
    if (p==NULL)
        return;

    p->colors[0] = darken_color(p->colors[0], 0.7f);    // BG
    p->colors[15] = lighten_color(p->colors[15], 0.5f); // FG
    p->colors[7] = lighten_color(p->colors[7], 0.4f);   // Term text
}

void palette_handle_neon_mode(PALETTE *p)
{
        if (ARGS.DEBUG != 0)
            log_c("Applying NEON MODE:\n\n");

        for (int i = 0; i < PALETTE_SIZE/2; i++)
        {
            if (i > 0)
            {
                HSL hsl = rgb_to_hsl(p->colors[i]);

                if (hsl.L <= 0.1f || hsl.L >= 0.9f)
                    continue;

                hsl.S = clamp_float(hsl.S * 1.25f, 0.6f, 1.0f);
                hsl.L = clamp_float(hsl.L * 1.15f, 0.3f, 0.9f);

                p->colors[i] = hsl_to_rgb(hsl);
            }

            if (ARGS.DEBUG != 0)
            {
                print_color(p->colors[i]);
                printf(" | (%d, %d, %d)\n", p->colors[i].R, p->colors[i].G, p->colors[i].B);
            }
        }
        if (ARGS.DEBUG != 0)
            log_c("\n");
}

PALETTE gen_palette(IMG *img)
{
	PALETTE palette = {.alpha = 1.0f};
    size_t total_pixels = img->size / 3;
    RGB *all_colors = (RGB *)img->pixels;
    int num_colors = 0;

    size_t starts[PALETTE_SIZE / 2] = {0};
    size_t ends[PALETTE_SIZE / 2] = {total_pixels};
    size_t num_boxes = 1;

    median_cut(all_colors, starts, ends, &num_boxes, PALETTE_SIZE / 2);

    int histogram[BINS][BINS][BINS] = {{{0}}};
    for (size_t i = 0; i < total_pixels; i++)
    {
        int r_bin = img->pixels[i * 3] / (256 / BINS);
        int g_bin = img->pixels[i * 3 + 1] / (256 / BINS);
        int b_bin = img->pixels[i * 3 + 2] / (256 / BINS);

        histogram[r_bin][g_bin][b_bin] = (histogram[r_bin][g_bin][b_bin] < INT_MAX) ? histogram[r_bin][g_bin][b_bin] + 1 : INT_MAX;
    }

    typedef struct {
        int count;
        int r_bin, g_bin, b_bin;
    } BinCount;

    BinCount top_bins[(PALETTE_SIZE / 2)] = {0};

    for (int r = 0; r < BINS; r++)
    {
        for (int g = 0; g < BINS; g++)
        {
            for (int b = 0; b < BINS; b++)
            {
                int count = histogram[r][g][b];
                if (count > top_bins[(PALETTE_SIZE / 2) - 1].count)
                {
                    top_bins[(PALETTE_SIZE / 2) - 1] = (BinCount){count, r, g, b};
                    for (int k = (PALETTE_SIZE / 2) - 1; k > 0 && top_bins[k].count > top_bins[k - 1].count; k--)
                    {
                        BinCount temp = top_bins[k];
                        top_bins[k] = top_bins[k - 1];
                        top_bins[k - 1] = temp;
                    }
                }
            }
        }
    }

    for (size_t i = 0; i < PALETTE_SIZE / 2; i++)
    {
        RGB avg_color = average_color(img, starts[i], ends[i]);
        RGB bin_color = bin_to_color(top_bins[i].r_bin, top_bins[i].g_bin, top_bins[i].b_bin);
        RGB blended_colors = blend_colors(avg_color, bin_color, 0.5f);

        if (ARGS.DEBUG != 0)
        {
            printf("(%d, %d, %d)", avg_color.R, avg_color.G, avg_color.B);
            printf(" - ");
            printf("(%d, %d, %d)", bin_color.R, bin_color.G, bin_color.B);
            printf(" = ");
            printf("(%d, %d, %d)", blended_colors.R, blended_colors.G, blended_colors.B);
            printf("\n");

            print_color(avg_color);
            printf(" - ");
            print_color(bin_color);
            printf(" = ");
            print_color(blended_colors);

            printf("\nLUM: %f", calculate_luminance(blended_colors));
            printf("\n\n");
        }

        palette.colors[num_colors++] = blended_colors;
    }

    size_t sample_points[] = {
        0,
        (img->height - 1) * img->width,
        (img->height - 1) * img->width + (img->width - 1),
        (img->height / 2) * img->width + (img->width / 2),
        (img->height / 4) * img->width + (img->width / 4),
        (img->height / 4) * img->width + 3 * (img->width / 4),
        3 * (img->height / 4) * img->width + (img->width / 4),
        3 * (img->height / 4) * img->width + 3 * (img->width / 4)
    };

    for (size_t j = 0; j < sizeof(sample_points) / sizeof(sample_points[0]) && num_colors < PALETTE_SIZE; j++)
    {
        size_t i = sample_points[j];
        if (i + 3 >= img->size) continue;

        RGB new_color = {img->pixels[i], img->pixels[i + 1], img->pixels[i + 2]};

        if (!is_color_too_similar(palette.colors, num_colors, new_color))
            new_color = palette.colors[num_colors++] = new_color;
        else
            new_color = blend_colors(new_color, palette.colors[j], 0.5);

        if (num_colors < PALETTE_SIZE)
            palette.colors[num_colors++] = new_color;
    }

    if (ARGS.DEBUG != 0)
        log_c("\n---\n");

    return palette;
}

/* Writes palete to stdout */
void print_palette(PALETTE pal)
{
    if (ARGS.QUIET != 0)
        return;

    for (size_t i=0; i<PALETTE_SIZE; i++)
    {
        print_color(pal.colors[i]);
        if (i+1 == PALETTE_SIZE/2) printf("\n");
    }
    printf("\n");
}

/* 
 * Write color palette to buffer, hex or rgb by setting up type
 */
char *palette_color(PALETTE pal, unsigned c_idx, enum COLOR_TYPES type)
{
    if (c_idx > PALETTE_SIZE - 1)
        return NULL;

    RGB color = pal.colors[c_idx];
    char *buffer = (char*)malloc(64);

    switch (type) {
    case HEX_t:
        sprintf(buffer, "%02x%02x%02x", color.R, color.G, color.B);
        break;
    case RGB_t:
        sprintf(buffer, "%d, %d, %d", color.R, color.G, color.B);
        break;
    case PERCENT_t:
	    sprintf(buffer, "%d, %d, %d", color.R*100/255, color.G*100/255, color.B*100/255);
	    break;
    case NORM_t:
	    sprintf(buffer, "%.3f, %.3f, %.3f", color.R/255.0, color.G/255.0, color.B/255.0);
	    break;
    case R_t:
        sprintf(buffer, "%d", color.R);
        break;
    case G_t:
        sprintf(buffer, "%d", color.G);
        break;
    case B_t:
        sprintf(buffer, "%d", color.B);
        break;
    }

    return buffer;
}

char *palette_alpha(float alpha, enum COLOR_TYPES type)
{
	char *buffer = (char *)malloc(8);
	switch (type) {
	case HEX_t:     sprintf(buffer, "%02x", (int)(alpha*255)); break;
	case RGB_t:     sprintf(buffer, "%d",   (int)(alpha*255)); break;
	case PERCENT_t: sprintf(buffer, "%d",   (int)(alpha*100)); break;
	case NORM_t:    sprintf(buffer, "%.3f", alpha);            break;
	case R_t:
	case G_t:
	case B_t:
		return NULL;
		break;
	}

	return buffer;
}

/* print gray-scale palettes */
void print_palette_gray_scale_iter(IMG *img, size_t iter)
{
    if (img == NULL) return;

    PALETTE pal;

    for (size_t i = 0; i < iter; i++)
    {
        ARGS.GRAY_SCALE = (float)i == 0 ? 0 : (float)((float)i/iter);

        sort_palette_by_luminance(&pal);

        printf("GRAYSCALE VALUE: %f\n", ARGS.GRAY_SCALE);
        print_palette(pal);
    }

    ARGS.GRAY_SCALE = -1.f;
}

/* Load image file using stb, return IMG structure */
IMG *img_load(char *filename)
{
    if (ARGS.IMAGE == NULL)
        err("No image provided");
    log_c("Loading image %s", ARGS.IMAGE);

    int width, height;
    int numberOfChannels;
    int forcedNumberOfChannels = 3;

    uint8_t *imageData = stbi_load(filename, &width, &height, &numberOfChannels, forcedNumberOfChannels);

    if (imageData == 0) err("Error while loading the file: %s", filename);

    IMG *img = malloc(sizeof(IMG));
    if (!img) err("Cannot allocate image metadata");
    img->width = (unsigned)width;
    img->height = (unsigned)height;
    img->size = (size_t)width * height * forcedNumberOfChannels;
    img->pixels = imageData;

    log_c("Loaded!");
    return img;
}

/* free all allocated stuff in IMG */
void img_free(IMG *img)
{
    stbi_image_free(img->pixels);
    free(img);
}

/* Use a separate descriptor so the shell's terminal flags stay unchanged. */
static int write_term_colors(const char *path, const char *buffer, size_t size)
{
    int fd = open(path, O_WRONLY | O_NONBLOCK | O_NOCTTY);
    if (fd == -1)
    {
        warn("Cannot update terminal: %s: %s", path, strerror(errno));
        return 0;
    }
    if (!isatty(fd))
    {
        warn("Cannot update terminal: %s: not a terminal", path);
        close(fd);
        return 0;
    }

    size_t written = 0;
    while (written < size)
    {
        ssize_t count = write(fd, buffer + written, size - written);
        if (count > 0)
            written += (size_t)count;
        else if (count == -1 && errno == EINTR)
            continue;
        else
        {
            warn("Cannot update terminal: %s: %s", path,
                 count == 0 ? "no write progress" : strerror(errno));
            close(fd);
            return 0;
        }
    }
    close(fd);
    return 1;
}

/* 
 * overides default terminal color variables from PALETTE
 * This works thanks to this (and chatgpt):
 * - https://github.com/dylanaraps/paleta
 * - https://github.com/alacritty/alacritty/issues/656
 * - http://pod.tst.eu/http://cvs.schmorp.de/rxvt-unicode/doc/rxvt.7.pod#XTerm_Operating_System_Commands
 *
 * Manipulate special colors.
 *   10 = foreground,
 *   11 = background,
 *   12 = cursor foreground,
 *   13 = mouse foreground,
 *   708 = terminal border background
 *
 *   \033]{index};{color}\007
 */
void set_term_colors(PALETTE pal)
{
    size_t succ = 0;
    if (ARGS.SKIP_TERM_COLORS == 0)
    {
        char buffer[1024];
        size_t offset = 0;

        const char *fmt_s = "\033]%d;#%s\033\\";
        const char *fmt_p = "\033]4;%d;#%s\033\\";
        /* most terminals don't support setting bg alpha w/ a control sequence,
         * or at least neither use these nor document the one they use; Foot has
         * adopted URXVT's; Terminology also has a sequence for this, but other
         * terminals interpret it as plain text and echo it, so it's omitted. */
        const char *fmt_a_wezterm = "\033]11;rgba:%02x/%02x/%02x/%02x\033\\";
        const char *fmt_a_urxvt   = "\033]11;[%d]#%s\033\\";

        /* Create the sequences */
        for (unsigned i = 0; i < PALETTE_SIZE; i++)
        {
            const char *color = palette_color(pal, i, HEX_t);
            offset += snprintf(buffer + offset, sizeof(buffer) - offset, fmt_p, i, color);
        }
        const char *bg_color     = palette_color(pal, 0,  HEX_t);
        const char *fg_color     = palette_color(pal, PALETTE_SIZE - 1, HEX_t);
        const char *cursor_color = palette_color(pal, PALETTE_SIZE - 1, HEX_t);
        const char *border_color = palette_color(pal, PALETTE_SIZE - 1, HEX_t);

        fg_color = fg_color ? fg_color : "FFFFFF";             /* Default to white */
        bg_color = bg_color ? bg_color : "000000";             /* Default to black */
        cursor_color = cursor_color ? cursor_color : "FFFFFF"; /* Default to white */
        border_color = border_color ? border_color : "000000"; /* Default to black */

        offset += snprintf(buffer + offset, sizeof(buffer) - offset, fmt_s, 10, fg_color);
        offset += snprintf(buffer + offset, sizeof(buffer) - offset, fmt_s, 11, bg_color);
        offset += snprintf(buffer + offset, sizeof(buffer) - offset, fmt_s, 12, cursor_color);
        offset += snprintf(buffer + offset, sizeof(buffer) - offset, fmt_s, 708, border_color);

        /* Turns URXVT pink, so it has to be written before fmt_a_urxvt */
        offset += snprintf(buffer + offset, sizeof(buffer) - offset, fmt_a_wezterm,
                           pal.colors[0].R, pal.colors[0].G, pal.colors[0].B, (int)(pal.alpha*255));
        offset += snprintf(buffer + offset, sizeof(buffer) - offset, fmt_a_urxvt, (int)(pal.alpha*100), bg_color);

        /* Broadcast the sequences to all terminal devices */
        glob_t globbuf;
        if (glob("/dev/pts/[0-9]*", GLOB_NOSORT, NULL, &globbuf) == 0)
        {
            for (size_t i = 0; i < globbuf.gl_pathc; i++)
            {
                succ += write_term_colors(globbuf.gl_pathv[i], buffer, offset);
            }
            globfree(&globbuf);
        }

        /*
         * Only write to stdout if it's a terminal,
         * to not conflict with other programs like jq
         */
        if (isatty(STDOUT_FILENO))
        {
            const char *path = ttyname(STDOUT_FILENO);
            if (path != NULL)
                succ += write_term_colors(path, buffer, offset);
            else
                warn("Cannot find stdout terminal: %s", strerror(errno));
        }

    }
    log_c("Set colors to [%zu] terminals!", succ);
}

char *process_addtional_variables(char *color, char *right_token, enum COLOR_TYPES type)
{
    if (color == NULL) return NULL;
    if (right_token == NULL) return color;
    char *result = NULL;

    hell_parser_t *p = hell_parser_create(right_token);
    if (hell_parser_delim(p, '=', 1) == HELL_PARSER_OK)
    {
        size_t var_size = p->pos - 1;
        size_t val_size = p->length - p->pos + 1;

        char *variable = calloc(1, var_size);
        char *value = calloc(1, val_size);

        strncpy(variable, p->input, var_size);
        strncpy(value, p->input + p->pos + 1, val_size);

        if (!strcmp(variable, "alpha"))
        {
            result = process_variable_alpha(color, value, type);
        }
    }

    if (result != NULL)
        return result;

     return color;
}

char *process_variable_alpha(char *color, char *value, enum COLOR_TYPES type)
{
    if (type == R_t || type == G_t || type == B_t || !is_between_01_float(value))
        return color;

    const float alpha_value = strtod(value, NULL);
    char *buffer = NULL;

    if (type == HEX_t)
    {
        buffer = malloc(sizeof(color) + 3); // 3 because 2 next hex aplha numbers
                                            // and 1 null termination
        int a = (int)(alpha_value * 255);
        sprintf(buffer, "%s%02x", color, a);
    }
    else // we can safely assume it's rgb
    {
        buffer = malloc(sizeof(color) + sizeof(",    "));
        sprintf(buffer, "%s, %f", color, alpha_value);
    }

    if (buffer != NULL)
        return buffer;

    return color;
}

/* 
 * Loads content from file file to buffer,
 * returns buffer if succeded, otherwise NULL
 */
char *load_file(char *filename)
{
    FILE *file = fopen(filename, "r");
    if (file == NULL)
        return NULL;

    fseek(file, 0, SEEK_END);
    int size = ftell(file);
    rewind(file);

    char *buffer = (char*)malloc(size + 1); // +1 for null terminator
    if (buffer == NULL)
    {
        warn("Failed to allocate memory for file buffer");
        fclose(file);
        return NULL;
    }

    int bytes_read = fread(buffer, 1, size, file);
    if (bytes_read != size)
    {
        perror("Failed to read the complete file");
        free(buffer);
        fclose(file);
        return NULL;
    }
    buffer[size] = '\0';

    fclose(file);

    return buffer;
}

/* 
 * reads content of all given and found templates paths,
 * and writes to specified or default output folder.
 */
void process_templating(PALETTE pal)
{
    if (ARGS.JSON && ARGS.COMFORT_MODE) { comfort_json(pal); return; }
    if (ARGS.JSON != 0)
    {
        TEMPLATE t;
        t.content = JSON_TEMPLATE;
        t.path = "";
        t.name = "";

        /* printf json template to stdout */
        process_template(&t, pal);
        fprintf(stdout, "%s",t.content);

        return;
    }

    if (ARGS.DEBUG != 0)
        log_c("Processing templates: ");

    TEMPLATE **templates;
    size_t templates_count, t_success = 0;

    if (ARGS.DEFAULT_TEMPLATE_FOLDER && !check_output_dir(ARGS.TEMPLATE_FOLDER))
        return;
    if (!check_output_dir(ARGS.OUTPUT)) return;

    /* Process templates loaded from folder */
    templates = get_template_structure_dir(ARGS.TEMPLATE_FOLDER, &templates_count);
    if (templates == NULL) return;

    for (size_t i = 0; i < templates_count; i++)
    {
        process_template(templates[i], pal);
        t_success += template_write(templates[i], ARGS.OUTPUT);
        if (ARGS.COMFORT_MODE) {
            free(templates[i]->content);
            free(templates[i]->path);
            free(templates[i]->name);
            free(templates[i]);
        }
    }
    if (ARGS.COMFORT_MODE) free(templates);

    log_c("Processed [%d/%d] templates!", t_success, templates_count);
}

enum COLOR_TYPES parse_color_type(const char *str)
{
    if (!strcmp(str, "rgb")) return RGB_t;
    if (!strcmp(str, "percent")) return PERCENT_t;
    if (!strcmp(str, "norm")) return NORM_t;

    switch (str[0]) {
    case 'r': return R_t;
    case 'g': return G_t;
    case 'b': return B_t;
    }

    return HEX_t;
}

enum COLOR_TYPES parse_alpha_type(const char *str)
{
    if (!strcmp(str, "rgb")) return RGB_t;
    if (!strcmp(str, "percent")) return PERCENT_t;
    if (!strcmp(str, "norm")) return NORM_t;
    return HEX_t;
}

/* Template operations use true HSL and keep precision until final formatting.
 * Palette-generation helpers retain their existing behavior. */
typedef struct {
    double h, s, l;
} TEMPLATE_HSL;

static TEMPLATE_HSL template_channels_to_hsl(double r, double g, double b)
{
    double hi = fmax(r, fmax(g, b)), lo = fmin(r, fmin(g, b));
    double delta = hi - lo;
    TEMPLATE_HSL result = {0, 0, (hi + lo) / 2};
    if (delta == 0) return result;
    result.s = delta / (1 - fabs(2 * result.l - 1));
    if (hi == r) result.h = fmod((g - b) / delta, 6);
    else if (hi == g) result.h = (b - r) / delta + 2;
    else result.h = (r - g) / delta + 4;
    result.h *= 60;
    if (result.h < 0) result.h += 360;
    return result;
}

static void template_hsl_channels(TEMPLATE_HSL color, double channels[3])
{
    double c = (1 - fabs(2 * color.l - 1)) * color.s;
    double x = c * (1 - fabs(fmod(color.h / 60, 2) - 1));
    double m = color.l - c / 2;
    double r = 0, g = 0, b = 0;
    if (color.h < 60) { r = c; g = x; }
    else if (color.h < 120) { r = x; g = c; }
    else if (color.h < 180) { g = c; b = x; }
    else if (color.h < 240) { g = x; b = c; }
    else if (color.h < 300) { r = x; b = c; }
    else { r = c; b = x; }
    channels[0] = fmin(1, fmax(0, r + m));
    channels[1] = fmin(1, fmax(0, g + m));
    channels[2] = fmin(1, fmax(0, b + m));
}

/* Average the most populated RGB bin, preserving its hue at reduced lightness. */
static RGB dominant_background(const IMG *img)
{
    size_t counts[BINS * BINS * BINS] = {0};
    for (size_t i = 0; i + 2 < img->size; i += 3)
    {
        unsigned r = img->pixels[i] / (256 / BINS);
        unsigned g = img->pixels[i + 1] / (256 / BINS);
        unsigned b = img->pixels[i + 2] / (256 / BINS);
        counts[(r * BINS + g) * BINS + b]++;
    }
    size_t winner = 0;
    for (size_t i = 1; i < BINS * BINS * BINS; i++)
        if (counts[i] > counts[winner]) winner = i;

    if (counts[winner] == 0) return (RGB){0, 0, 0};
    double sums[3] = {0};
    for (size_t i = 0; i + 2 < img->size; i += 3)
    {
        unsigned r = img->pixels[i] / (256 / BINS);
        unsigned g = img->pixels[i + 1] / (256 / BINS);
        unsigned b = img->pixels[i + 2] / (256 / BINS);
        if ((r * BINS + g) * BINS + b == winner)
            for (int c = 0; c < 3; c++) sums[c] += img->pixels[i + c];
    }
    double divisor = (double)counts[winner] * 255;
    TEMPLATE_HSL color = template_channels_to_hsl(sums[0] / divisor, sums[1] / divisor, sums[2] / divisor);
    color.l *= 0.35;
    color.s = fmin(color.s, 0.45);
    double channels[3];
    template_hsl_channels(color, channels);
    return (RGB){(uint8_t)lround(channels[0] * 255),
                 (uint8_t)lround(channels[1] * 255),
                 (uint8_t)lround(channels[2] * 255)};
}

static void template_skip_spaces(const char **p)
{
    while (**p && strchr(" \t\r\n", **p)) (*p)++;
}

static int template_identifier(const char **p, char *name, size_t size)
{
    template_skip_spaces(p);
    size_t n = 0;
    while ((**p >= 'a' && **p <= 'z') || (**p >= '0' && **p <= '9') || **p == '_')
    {
        if (n + 1 >= size) return 0;
        name[n++] = *(*p)++;
    }
    name[n] = '\0';
    template_skip_spaces(p);
    return n != 0;
}

static int template_number(const char **p, double *number)
{
    template_skip_spaces(p);
    char *end;
    errno = 0;
    *number = strtod(*p, &end);
    if (end == *p || errno == ERANGE || !isfinite(*number)) return 0;
    *p = end;
    template_skip_spaces(p);
    return 1;
}

/* Return a newly allocated result, or NULL for an invalid operation expression. */
static char *template_color_expression(const char *expression, PALETTE pal)
{
    const char *p = expression;
    char name[32];
    enum COLOR_TYPES type = HEX_t;

    if (!template_identifier(&p, name, sizeof(name))) return NULL;
    int index = -1;
    if (!strcmp(name, "background")) index = 0;
    else if (!strcmp(name, "foreground") || !strcmp(name, "cursor") || !strcmp(name, "border"))
        index = PALETTE_SIZE - 1;
    else if (!strcmp(name, "alpha")) {
	    char *result = malloc(8);
	    template_skip_spaces(&p);
	    if (*p) return NULL; /* %% alpha %% takes no variables, operations, or filters */

	    if (!*name || !strcmp(name, "hex")) snprintf(result, 8, "%02x", (int)(pal.alpha*255));
	    else if (!strcmp(name, "rgb")) snprintf(result, 8, "%d", (int)(pal.alpha*255));
	    else if (!strcmp(name, "norm")) snprintf(result, 8, "%.3f", pal.alpha);
	    else if (!strcmp(name, "percent")) snprintf(result, 8, "%d", (int)(pal.alpha*100));
	    else return NULL;
	    printf("name: %s", name);
	    return result;
    }
    else
    {
        for (int i = 0; i < PALETTE_SIZE; i++)
        {
            char candidate[32];
            snprintf(candidate, sizeof(candidate), "color%d", i);
            if (!strcmp(name, candidate)) { index = i; break; }
        }
    }
    RGB source;
    if (index != -1) source = pal.colors[index];
    else if (!comfort_resolve(name, &source)) return NULL;
    TEMPLATE_HSL color = template_channels_to_hsl(source.R / 255.0, source.G / 255.0, source.B / 255.0);
    int operations = 0;
    while (*p == '.')
    {
        p++;
        if (!template_identifier(&p, name, sizeof(name))) return NULL;
        if (*p != '(')
        {
            if (!strcmp(name, "hex")) type = HEX_t;
            else if (!strcmp(name, "rgb")) type = RGB_t;
            else if (!strcmp(name, "percent")) type = PERCENT_t;
            else if (!strcmp(name, "norm")) type = NORM_t;
            else if (!strcmp(name, "r")) type = R_t;
            else if (!strcmp(name, "g")) type = G_t;
            else if (!strcmp(name, "b")) type = B_t;
            else return NULL;
            break; /* A format must be the final suffix. */
        }
        p++;
        template_skip_spaces(&p);
        double amount = 0;
        int no_argument = !strcmp(name, "complement") || !strcmp(name, "grayscale") || !strcmp(name, "invert");
        if (!no_argument && !template_number(&p, &amount)) return NULL;
        if (*p != ')') return NULL;
        p++;
        template_skip_spaces(&p);
        int factor = !strcmp(name, "contrast") || !strcmp(name, "brightness");
        if (factor && amount < 0) return NULL;
        if (!no_argument && !factor && strcmp(name, "rotate") && (amount < 0 || amount > 1)) return NULL;

        if (!strcmp(name, "saturate")) color.s = fmin(1, color.s + amount);
        else if (!strcmp(name, "desaturate")) color.s = fmax(0, color.s - amount);
        else if (!strcmp(name, "lighten")) color.l = fmin(1, color.l + amount);
        else if (!strcmp(name, "darken")) color.l = fmax(0, color.l - amount);
        else if (!strcmp(name, "saturation")) color.s = amount;
        else if (!strcmp(name, "lightness")) color.l = amount;
        else if (!strcmp(name, "rotate")) color.h = fmod(color.h + fmod(amount, 360) + 360, 360);
        else if (!strcmp(name, "complement")) color.h = fmod(color.h + 180, 360);
        else if (!strcmp(name, "grayscale")) color.s = 0;
        else if (!strcmp(name, "invert"))
        {
            color.h = fmod(color.h + 180, 360);
            color.l = 1 - color.l;
        }
        else if (!strcmp(name, "sepia") || factor)
        {
            double rgb[3], filtered[3];
            template_hsl_channels(color, rgb);
            if (!strcmp(name, "sepia"))
            {
                filtered[0] = rgb[0] * 0.393 + rgb[1] * 0.769 + rgb[2] * 0.189;
                filtered[1] = rgb[0] * 0.349 + rgb[1] * 0.686 + rgb[2] * 0.168;
                filtered[2] = rgb[0] * 0.272 + rgb[1] * 0.534 + rgb[2] * 0.131;
                for (int i = 0; i < 3; i++)
                    filtered[i] = rgb[i] + amount * (filtered[i] - rgb[i]);
            }
            else
            {
                for (int i = 0; i < 3; i++)
                    filtered[i] = !strcmp(name, "brightness") ? rgb[i] * amount : (rgb[i] - 0.5) * amount + 0.5;
            }
            for (int i = 0; i < 3; i++) filtered[i] = fmin(1, fmax(0, filtered[i]));
            color = template_channels_to_hsl(filtered[0], filtered[1], filtered[2]);
        }
        else return NULL;
        operations++;
    }
    if (!operations && !ARGS.COMFORT_MODE) return NULL;
    double alpha = -1;
    if (*p)
    {
        if (!template_identifier(&p, name, sizeof(name)) || strcmp(name, "alpha") || *p != '=') return NULL;
        p++;
        if (!template_number(&p, &alpha) || alpha < 0 || alpha > 1) return NULL;
    }
    if (*p) return NULL;

    double channels[3];
    template_hsl_channels(color, channels);
    RGB rgb = {(uint8_t)lround(channels[0] * 255),
               (uint8_t)lround(channels[1] * 255),
               (uint8_t)lround(channels[2] * 255)};
    char *result = malloc(64);
    if (!result) err("Failed to allocate template color");
    size_t len;
    switch (type)
    {
        case HEX_t:
            snprintf(result, 64, "%02x%02x%02x", rgb.R, rgb.G, rgb.B);
            if (alpha >= 0) snprintf(result + 6, 58, "%02x", (unsigned)(alpha * 255));
            break;
        case RGB_t:
	        len = snprintf(result, 64, "%u, %u, %u", rgb.R, rgb.G, rgb.B);
            if (alpha >= 0) snprintf(result + len, 64 - len, ", %f", alpha);
            break;
        case PERCENT_t:
	        len = snprintf(result, 64, "%u, %u, %u", rgb.R*100/255, rgb.G*100/255, rgb.B*100/255);
	        if (alpha >= 0) snprintf(result + len, 64 - len, ", %f", alpha);
	        break;
        case NORM_t:
	        len = snprintf(result, 64, "%f, %f, %f", rgb.R/255.0, rgb.G/255.0, rgb.B/255.0);
	        if (alpha >= 0) snprintf(result + len, 64 - len, ", %f", alpha);
	        break;
        case R_t: snprintf(result, 64, "%u", rgb.R); break;
        case G_t: snprintf(result, 64, "%u", rgb.G); break;
        case B_t: snprintf(result, 64, "%u", rgb.B); break;
    }
    return result;
}

/* The opt-in renderer uses the shared color-expression evaluator for simple
 * roles as well as operations. Preserve literal whitespace and escaped %%.
 * Classic rendering is deliberately unchanged. */
static void comfort_process_template(TEMPLATE *t, PALETTE pal)
{
    char *loaded = t->content ? NULL : load_file(t->path);
    const char *source = t->content ? t->content : loaded;
    if (!source) { warn("Failed to open template: %s", t->path); return; }
    size_t capacity = strlen(source) + 1, length = 0;
    char *buffer = malloc(capacity);
    if (!buffer) err("Cannot allocate template buffer");
    for (const char *p = source; *p;) {
        char literal[2] = {0};
        const char *value = literal;
        char *allocated = NULL;
        if (p[0] == '\\' && p[1] == '%') { literal[0] = '%'; p += 2; }
        else if (p[0] == '%' && p[1] == '%') {
            const char *end = strstr(p + 2, "%%");
            if (!end) { literal[0] = *p++; }
            else {
                size_t n = (size_t)(end - p - 2);
                char *expression = malloc(n + 1);
                if (!expression) err("Cannot allocate template expression");
                memcpy(expression, p + 2, n); expression[n] = '\0';
                const char *start = expression;
                template_skip_spaces(&start);
                size_t trimmed = strlen(start);
                while (trimmed && strchr(" \t\r\n", start[trimmed-1])) trimmed--;
                if (trimmed == 9 && !strncmp(start, "wallpaper", 9)) {
                    size_t name_length = strlen(t->name);
                    if (name_length >= 5 && !strcmp(t->name + name_length - 5, ".json")) {
                        allocated = comfort_json_escape(ARGS.IMAGE);
                        value = allocated;
                    } else value = ARGS.IMAGE;
                }
                else {
                    allocated = template_color_expression(expression, pal);
                    if (!allocated) {
                        warn("Invalid color expression in template %s: %s", t->name, expression);
                        allocated = malloc(n + 5);
                        if (!allocated) err("Cannot allocate template expression");
                        snprintf(allocated, n + 5, "%%%%%s%%%%", expression);
                    }
                    value = allocated;
                }
                free(expression);
                p = end + 2;
            }
        } else { literal[0] = *p++; }
        size_t n = strlen(value);
        if (length + n + 1 > capacity) {
            capacity = (length + n + 1)*2;
            char *grown = realloc(buffer, capacity);
            if (!grown) err("Cannot grow template buffer");
            buffer = grown;
        }
        memcpy(buffer + length, value, n); length += n;
        free(allocated);
    }
    buffer[length] = '\0';
    free(loaded);
    t->content = buffer;
}

/* load t->path file to buffer and replaces content between delim with colors from PALETTE colors */
void process_template(TEMPLATE *t, PALETTE pal)
{
    if (t == NULL) return;
    if (ARGS.COMFORT_MODE) { comfort_process_template(t, pal); return; }

    if (ARGS.DEBUG != 0)
        log_c("  - generating template buffer: %s", t->name);

    char *template_buffer = calloc(1, 1);
    size_t template_size = 0;
    int last_pos = 0;
    int buffrd_pos = 0;

    char *file_content = NULL;
    if (t->content == NULL)
    {
        file_content = load_file(t->path);
        if (file_content == NULL)
        {
            warn("Failed to open file: %s", t->path);
            return;
        }
    }
    else
    {
        file_content = t->content;
    }

    hell_parser_t *p = hell_parser_create(file_content);
    if (p == NULL)
    {
        t->content = NULL;
        return;
    }

    int skip = 0;
    while (!hell_parser_eof(p))
    {
        char ch;
        if (hell_parser_next(p, &ch) == HELL_PARSER_OK)
        {
            if (ch == HELLWAL_DELIM)
            {
                /* escape delim */
                if (skip == 1)
                {
                    template_size += 2;
                    template_buffer = realloc(template_buffer, template_size);
                    if (template_buffer == NULL) return;

                    strncat(template_buffer, p->input + p->pos - 1, 1);
                    buffrd_pos = p->pos;

                    skip = 0;
                }
                else
                {
		    int is_double_delim = 0;
		    if (p->pos < p->length && p->input[p->pos] == HELLWAL_DELIM)
                    {
                        is_double_delim = 1;
                    }
                    
                    if (!is_double_delim)
                    {
                        /* It's a single %, just add it to the buffer and continue */
                        int size_before_delim = p->pos - buffrd_pos;
                        if (size_before_delim > 0)
                        {
                            template_size += size_before_delim + 1;
                            template_buffer = realloc(template_buffer, template_size);
                            strncat(template_buffer, p->input + buffrd_pos, size_before_delim);
                        }
                        buffrd_pos = p->pos;
                        continue;
                    }

                    p->pos -= 1;
                    int idx = 0;
                    size_t len = 0;
                    char *var_arg = NULL;
                    char *delim_buf = NULL;
                    enum COLOR_TYPES type = HEX_t;

                    last_pos = p->pos + 1;

                    int size_before_delim = last_pos - buffrd_pos - 1;
                    if (size_before_delim > 0)
                    {
                        template_size += size_before_delim + 1;
                        template_buffer = realloc(template_buffer, template_size);
                        strncat(template_buffer, p->input + buffrd_pos, size_before_delim);
                    }

                    /* extract hellwal template style from templates:
                     *
                     * example:
                     *    ```template.hellwal
                     *
                     *      random text here
                     *      some randome values
                     *
                     *      %% color1.hex %%  \
                     *      %% color2.hex %%   → -- this is being proccessed by hell_parser
                     *      %% color3.hex %%  /
                     *
                     *    ```
                     *
                     */
                    if (hell_parser_delim_buffer_between(p, HELLWAL_DELIM, HELLWAL_DELIM_COUNT, &delim_buf) == HELL_PARSER_OK)
                    {
                        /* Keep existing placeholders on their original parsing path. */
                        if (strchr(delim_buf, '(') != NULL)
                        {
                            char *rendered = template_color_expression(delim_buf, pal);
                            if (rendered == NULL)
                            {
                                warn("Invalid color expression in template %s: %s", t->name, delim_buf);
                                rendered = malloc(strlen(delim_buf) + 5);
                                if (!rendered) err("Failed to allocate template expression");
                                sprintf(rendered, "%%%%%s%%%%", delim_buf);
                            }
                            template_size += strlen(rendered) + 1;
                            template_buffer = realloc(template_buffer, template_size);
                            if (!template_buffer) err("Failed to allocate template buffer");
                            strcat(template_buffer, rendered);
                            free(rendered);
                            free(delim_buf);
                            buffrd_pos = p->pos;
                            skip = 0;
                            continue;
                        }
                        remove_extra_whitespaces(delim_buf);
                        hell_parser_t *pdt = hell_parser_create(delim_buf);
                        char *L_TOKEN = NULL;
                        char *R_TOKEN = NULL;

                        if (pdt == NULL)
                            err("Failed to allocate parser");

                        /* tokenize it by ' ':
                         *
                         *  %%color0.hex alpha=0.1%    -   this will turn into: 
                         *    L_TOKEN = "color0.hex";
                         *    R_TOKEN = "alpha=1.1";
                         *
                         * --------------------------------------------------
                         *
                         *  %%color4 alpha=0.5%%
                         *    L_TOKEN = "color4";
                         *    R_TOKEN = "alpha=0.5";
                         *
                         * --------------------------------------------------
                         *
                         *  %%color7%%"   -   hell_parser_delim will fail and go to else statement
                         *    L_TOKEN = "color7";
                         *    R_TOKEN = NULL;
                         *
                         */

                        if (hell_parser_delim(pdt, ' ', 1) == HELL_PARSER_OK) // TODO: make it work with other variables
                                                                              // (that dont exist yet) - for now this function
                                                                              // assumes that there are no more than 2 variables
                                                                              // provided (e.g. color1 + alpha for example)
                        {
                            size_t l_size = pdt->pos - 1;
                            size_t r_size = pdt->length - pdt->pos;

                            char *left  = calloc(1, l_size);
                            char *right = calloc(1, r_size);

                            strncpy(left, pdt->input, l_size);
                            strncpy(right, pdt->input + pdt->pos, r_size);

                            if (ARGS.DEBUG != 0)
                                log_c("\nLEFT: %s\nRIGHT: %s\n", left, right);

                            L_TOKEN = left;
                            R_TOKEN = right;

                            if (!strcmp(L_TOKEN, "") ||
                                    (R_TOKEN != NULL && !strcmp(R_TOKEN, "")))
                            {
                                free(R_TOKEN);
                                R_TOKEN = NULL;
                                L_TOKEN = delim_buf;
                            }
                            
                            if (ARGS.DEBUG != 0)
                            {
                                log_c("--------------------------------------------------");
                                log_c("L_TOKEN: %s", L_TOKEN);
                                log_c("R_TOKEN: %s", R_TOKEN);
                            }
                        }
                        else
                        {
                            L_TOKEN = delim_buf;
                        }

                        hell_parser_t *pd = hell_parser_create(L_TOKEN);
                        if (pd == NULL)
                            err("Failed to allocate parser");

                        if (hell_parser_delim(pd, '.', 1) == HELL_PARSER_OK)
                        {
                            size_t l_size = pd->pos - 1;
                            size_t r_size = pd->length - pd->pos;

                            char *left  = calloc(1, l_size);
                            char *right = calloc(1, r_size);

                            strncpy(left, pd->input, l_size);
                            strncpy(right, pd->input + pd->pos, r_size);

                            remove_whitespaces(left);
                            remove_whitespaces(right);

                            /*
                             * Checks if the color keyword is valid.
                             * Also checks if there is a color type, and defaults to hex if not.
                             */
                            idx = is_color_palette_var(left);
                            if (idx != -1 && pd->pos < pd->length)
                            {
                                type = parse_color_type(right);
                                var_arg = palette_color(pal, idx, type);
                            }
                            else if (!strcmp(left, "foreground") || !strcmp(left, "cursor") || !strcmp(left, "border"))
                            {
                                type = parse_color_type(right);
                                var_arg = palette_color(pal, PALETTE_SIZE - 1, type);
                            }
                            else if (!strcmp(left, "background"))
                            {
                                type = parse_color_type(right);
                                var_arg = palette_color(pal, 0, type);
                            }
                            else if (!strcmp(left, "alpha"))
                            {
	                            type = parse_alpha_type(right);
	                            var_arg = palette_alpha(pal.alpha, type);
                            }

                            free(left);
                            free(right);
                        }
                        /* check if an argument stands for wallpaper path */
                        else if (!strcmp(delim_buf, "wallpaper"))
                        {
                            if (ARGS.IMAGE != NULL)
                            {
                                len = strlen(ARGS.IMAGE);
                                var_arg = ARGS.IMAGE;
                            }
                            else if (ARGS.THEME)
                                var_arg = ARGS.THEME;
                            else
                                var_arg = "";
                        }
                        /* check other keywords */
                        else if (!strcmp(delim_buf, "foreground") || !strcmp(delim_buf, "cursor") || !strcmp(delim_buf, "border"))
                            var_arg = palette_color(pal, PALETTE_SIZE - 1, HEX_t);
                        else if (!strcmp(delim_buf, "background"))
                            var_arg = palette_color(pal, 0, HEX_t);
                        else if (!strcmp(delim_buf, "alpha"))
	                        var_arg = palette_alpha(pal.alpha, HEX_t);
                        else
                        {
                            /* '.' was not found, try to find color, put hex by default on it */
                            idx = is_color_palette_var(L_TOKEN);

                            if (idx != -1)
                                var_arg = palette_color(pal, idx, HEX_t);
                        }

                        if (var_arg != NULL)
                        {
                            // process alpha if provided by R_TOKEN
                            var_arg = process_addtional_variables(var_arg, R_TOKEN, type);

                            len = strlen(var_arg);
                            template_size += len + 1;
                            template_buffer = realloc(template_buffer, template_size);
                            if (template_buffer == NULL) return;
                            strcat(template_buffer, var_arg);
                        }

                        /* Update last read buffer position */
                        buffrd_pos = p->pos;

                        skip = 0;
                        free(delim_buf);
                        hell_parser_destroy(pd);
                        hell_parser_destroy(pdt);
                    }
                }
            }
            /* this is for escaping template delim */
            else if (ch == '\\')
            {
                skip = 1;
            }
            else
                skip = 0;
        }
    }

    /* 
     * If content of template does not end on delim,
     * add rest of the content
     */
    if ((size_t)buffrd_pos < p->length)
    {
        size_t size = p->length - buffrd_pos;

        template_size += size + 1;
        template_buffer = realloc(template_buffer, template_size);
        if (template_buffer == NULL) 
            return;

        strncat(template_buffer, p->input + buffrd_pos, size);
    }

    hell_parser_destroy(p);

    t->content = template_buffer;
}

/* return array of TEMPLATE structure of files in directory */
TEMPLATE **get_template_structure_dir(const char *dir_path, size_t *_size)
{
    if (dir_path == NULL) return NULL;

    TEMPLATE **t_arr = NULL;
    size_t size = 0;

    DIR *dir = opendir(dir_path);
    if (dir == NULL)
    {
        warn("Cannot access directory: %s", dir_path);
        return NULL;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL)
    {
        size_t path_len = strlen(dir_path) + strlen(entry->d_name) + 2; // +2 for '/' and '\0'
        char *full_path = malloc(path_len);
        if (full_path == NULL)
        {
            perror("Failed to allocate memory for file path");
            closedir(dir);
            return NULL;
        }
        snprintf(full_path, path_len, "%s/%s", dir_path, entry->d_name);

        /* Follow symlinks and support filesystems without entry type information. */
        struct stat st;
        if (stat(full_path, &st) == -1)
        {
            warn("Cannot access template: %s: %s", full_path, strerror(errno));
            free(full_path);
            continue;
        }
        if (!S_ISREG(st.st_mode))
        {
            free(full_path);
            continue;
        }

        TEMPLATE **new_t_arr = realloc(t_arr, (size + 1) * sizeof(TEMPLATE*));
        if (new_t_arr == NULL)
        {
            perror("Failed to allocate memory for templates array");
            free(full_path);
            closedir(dir);
            free(t_arr);
            return NULL;
        }
        t_arr = new_t_arr;

        t_arr[size] = calloc(1 ,sizeof(TEMPLATE));
        t_arr[size]->path = full_path;
        t_arr[size]->name = strdup(entry->d_name);

        size++;
    }

    closedir(dir);

    if (_size)
        *_size = size;

    return t_arr;
}

/* 
 * write generated template to dir,
 * returns 1 on success
 */
size_t template_write(TEMPLATE *t, char *dir)
{
    if (t == NULL || dir == NULL) return 0;
    if (t->content == NULL) return 0;

    char *path = join_path(dir, t->name);

    FILE *f = fopen(path, "w");
    if (f == NULL)
    {
        warn("Cannot write to file: %s: %s", path, strerror(errno));
        free(path);
        return 0;
    }

    fprintf(f, "%s", t->content);
    
    if (ARGS.DEBUG != 0)
        log_c("  - wrote template to: %s\n", path);

    fclose(f);
    free(path);

    return 1;
}

/*
 * check in directory for theme with provided name,
 * if not exist, try to open it as a path */
char *load_theme(char *themename)
{
    log_c("Loading static theme: %s", ARGS.THEME);
    DIR *dir = opendir(ARGS.THEME_FOLDER);
    char *t = NULL;
    struct dirent *entry;

    if (dir == NULL)
        warn("Cannot access directory: %s", ARGS.THEME_FOLDER);
    else
    {
        while ((entry = readdir(dir)) != NULL)
        {
            if (entry->d_type == DT_REG && strcmp(entry->d_name, themename) == 0)
            {
                size_t path_len = strlen(ARGS.THEME_FOLDER) + strlen(entry->d_name) + 2; // +2 for '/' and '\0'
                char *path = malloc(path_len);
                if (path == NULL) {
                    perror("Failed to allocate memory for file path");
                    closedir(dir);
                    return NULL;
                }

                sprintf(path, "%s/%s", ARGS.THEME_FOLDER, entry->d_name); 
                t = load_file(path);
                free(path);
                
                if (t != NULL) {
                    closedir(dir);
                    return t;
                }
            }
        }
        closedir(dir);
    }
    t = load_file(themename);
    if (t != NULL)
        return t;

    warn("Failed to open file: %s", themename);
    return NULL;
}

int hex_to_rgb(const char *hex, RGB *p)
{
    if (!hex || hex[0] != '#' || (strlen(hex) != 7 && strlen(hex) != 4)) {
        return 0;
    }

    if (strlen(hex) == 7) {
        // #RRGGBB format
        p->R = (int)strtol(hex + 1, NULL, 16) >> 16 & 0xFF;
        p->G = (int)strtol(hex + 3, NULL, 16) >> 8 & 0xFF;
        p->B = (int)strtol(hex + 5, NULL, 16) & 0xFF;
    } else if (strlen(hex) == 4) {
        // #RGB format (expand each digit to 2 digits)
        p->R = (int)strtol((char[]){hex[1], hex[1], '\0'}, NULL, 16);
        p->G = (int)strtol((char[]){hex[2], hex[2], '\0'}, NULL, 16);
        p->B = (int)strtol((char[]){hex[3], hex[3], '\0'}, NULL, 16);
    }

    return 1;
}

int is_color_palette_var(char *name)
{
    for (size_t i = 0; i < PALETTE_SIZE; i++) {
        char col[16];
        sprintf(col, "color%lu", i);

        if (strcmp(col, name) == 0)
            return i;
    }
    return -1;
}

/* process theme, return color palette - return 0 on error */
int process_theme(char *t, PALETTE *pal)
{
    if (t == NULL)
        return 0;

    int processed_colors = 0;
    hell_parser_t *p = hell_parser_create(t);

    if (p == NULL) 
        err("Failed to create parser");

    pal->alpha = 1.0f;

    while (!hell_parser_eof(p))
    {
        char ch;
        if (hell_parser_next(p, &ch) == HELL_PARSER_OK)
        {
            if (ch == HELLWAL_DELIM)
            {
                p->pos -= 1;  
                char *delim_buf = NULL;

                if (hell_parser_delim_buffer_between(p, HELLWAL_DELIM, HELLWAL_DELIM_COUNT, &delim_buf) == HELL_PARSER_OK)
                {
                    hell_parser_t *pd = hell_parser_create(delim_buf);
                    if (pd == NULL)
                        err("Failed to allocate parser");

                    if (hell_parser_delim(pd, '=', 1) == HELL_PARSER_OK) {
                        size_t var_size = pd->pos - 1;
                        size_t val_size = pd->length - pd->pos + 1;

                        char *variable = calloc(1, var_size + 1);
                        char *value = calloc(1, val_size);

                        if (!variable || !value) err("Failed to allocate theme variable");

                        strncpy(variable, pd->input, var_size);
                        memcpy(value, pd->input + pd->pos, val_size - 1);

                        remove_whitespaces(variable);
                        remove_whitespaces(value);

                        RGB p;
                        if (hex_to_rgb(value, &p))
                        {
                            int idx = is_color_palette_var(variable);
                            if (idx != -1) {
                                pal->colors[idx] = p;
                                processed_colors++;
                            }
                        }
                        else if (strcmp(variable, "alpha") == 0)
                        {
	                        char *tail;
	                        float alpha = strtol(value, &tail, 10) / 100.0;
	                        if (tail > value && alpha <= 1.0f && alpha >= 0.0f)
		                        pal->alpha = alpha;
	                        else
		                        processed_colors = -1;
                        }
                        free(variable);
                        free(value);
                    }

                    hell_parser_destroy(pd);
                    free(delim_buf);
                }
            }
        }
    }
    hell_parser_destroy(p);

    if (processed_colors == PALETTE_SIZE)
        return 1;

    return 0;
}

PALETTE process_themeing(char *theme)
{
    char *t = load_theme(theme);
    PALETTE pal;

    if (t!=NULL)
    {
        if (!process_theme(t, &pal))
            err("Missing color or bad expression in color palette: %s", theme);
        free(t);
    }
    else
        err("Theme not found: %s", theme);

    return pal;
}

/***
 * MAIN
 ***/
int main(int argc, char **argv)
{
    /* read cmd line arguments, and set default ones */
    if (set_args(argc,argv) != 0)
        err("arguments error");

    if (ARGS.CLEAR_CACHE) return palette_cache_clear();

    PALETTE pal = {0};
    char *cache_path = palette_cache_path();
    if (!palette_cache_read(cache_path, &pal)) {
        pal = get_color_palette(pal);
        apply_addtional_arguments(&pal);
        palette_cache_write(cache_path, &pal);
    }
    free(cache_path);
    if (ARGS.COMFORT_MODE) comfort_diagnostics(&pal);

    /* print palette colors as blocks*/
    print_palette(pal);

    /* set terminal colors using ANSI escape codes */
    set_term_colors(pal);

    /* read template files, process them and write results to --output */
    process_templating(pal);

    /* Run script or command from --script argument */
    run_script(ARGS.SCRIPT);

    return 0;
}
