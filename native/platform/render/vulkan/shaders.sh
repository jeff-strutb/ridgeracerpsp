#!/bin/sh
# shaders.sh: compiles shaders/ to SPIR-V and writes rdr_vk_spv.h, which is committed, so building
# the game needs no shader compiler. Run it after editing a shader (glslangValidator, from glslang
# or the Vulkan SDK).
set -e
cd "$(dirname "$0")"
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT

one() {     # name in the header, source, defines...
    name=$1 src=$2
    shift 2
    glslangValidator -V --target-env vulkan1.1 --quiet -g0 "$@" -o "$T/$name.spv" "shaders/$src"
    if command -v spirv-val >/dev/null 2>&1; then spirv-val --target-env vulkan1.1 "$T/$name.spv"; fi
    glslangValidator -V --target-env vulkan1.1 --quiet -g0 "$@" --vn "$name" -o "$T/$name.h" "shaders/$src"
    sed -n '/^const uint32_t/,$p' "$T/$name.h" | sed 's/^const/static const/' >> "$T/all"
}

one k_draw_vert             draw.vert
one k_draw_vert_clip        draw.vert -DCLIP
one k_draw_vert_skin        draw.vert -DSKINNED
one k_draw_vert_skin_clip   draw.vert -DSKINNED -DCLIP
one k_draw_frag             draw.frag
one k_draw_frag_dual        draw.frag -DDUAL
one k_quad_vert             quad.vert
one k_quad_frag             quad.frag
{
    echo "/* rdr_vk_spv.h: the SPIR-V of shaders/, written by shaders.sh: do not edit. */"
    cat "$T/all"
} > rdr_vk_spv.h
