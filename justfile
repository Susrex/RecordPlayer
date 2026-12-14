set lazy

# Read port from arudino-cli board list, example output:
# > arduino-cli board list
# Port           Protocol   Type                Board Name FQBN Core
# /dev/ttyUSB0   serial     Serial Port (USB)   Unknown
PORT := "/dev/ttyUSB0"
# Set name manually, chineese clone does not report it
FQBN := "arduino:avr:uno"
MONITOR_BAUD := "9600"

default:
    @just --list

arduino-detect:
    @arduino-cli board list
    @echo "Stored Port: {{ PORT }}"
    @echo "Stored Target FQBN:   {{ FQBN }}"

# Create a new sketch, attach board, and generate compilation database for clangd
[no-cd]
arduino-new name: && (arduino-generate-compile-commands name)
    @if [ -d "{{ name }}" ]; then \
        echo "Error: Directory '{{ name }}' already exists." && exit 1; \
    fi
    @arduino-cli sketch new {{ name }}
    @# Prepend #include <Arduino.h>
    @echo -e "#include <Arduino.h>\n$(cat {{ name }}/{{ name }}.ino)" > {{ name }}/{{ name }}.ino
    @# Attach board to generate sketch.yaml
    @arduino-cli board attach --port {{ PORT }} --fqbn {{ FQBN }} {{ name }}

# Generate compile_commands.json for clangd
[no-cd]
arduino-generate-compile-commands project build_dir=(project + "/build") cmp_cmnds="compile_commands.json":
    @# Compile with local build-path to generate compile_commands.json
    @arduino-cli compile --build-path {{ project }}/build {{ project }}
    @# Symlink compile_commands.json to the sketch root
    @ln --symbolic --relative {{ build_dir }}/{{ cmp_cmnds }} {{ project }}/{{ cmp_cmnds }}

[no-cd]
arduino-compile project=".":
    @arduino-cli compile {{ project }}

[no-cd]
arduino-upload project=".": (arduino-compile project)
    @# Use the settings stored in sketch.yaml
    @# instead of:
    @#  arduino-cli compile --upload -p {{ PORT }} --fqbn {{ FQBN }} {{ project }}
    @arduino-cli upload {{ project }}

arduino-monitor:
    @arduino-cli monitor --port {{ PORT }} -c baudrate={{ MONITOR_BAUD }}

[no-cd]
arduino-debug project=".": (arduino-upload project) arduino-monitor

[working-directory("report")]
report:
    latexmk --pdf
