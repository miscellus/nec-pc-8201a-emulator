#version 300 es
precision highp float;
precision highp int;

in vec2 v_texCoord;
out vec4 fragColor;

uniform sampler2D u_image;
uniform vec2 u_resolution;
uniform vec2 u_aaWidth;
uniform vec3 u_colorBg;
uniform vec3 u_colorPixel;
uniform vec3 u_colorShadow;

const float PIXEL_GAP = 0.1;
const vec2  SHADOW_OFFSET = vec2(0.3, 0.5); // In cell units (e.g. ~0.25-0.45)
const float BORDER_WIDTH = 2.0;

float hash(vec2 p) {
    uvec2 q = uvec2(floor(p));
    uint n = q.x * 0x9E3779B9u + q.y * 0x85EBCA6Bu;
    n ^= n >> 16u;
    n *= 0x7FEB352Du;
    n ^= n >> 15u;
    n *= 0x846CA68Bu;
    n ^= n >> 16u;
    return float(n >> 8u) * (1.0 / 16777216.0);
}

float pixelMask(vec2 p, vec2 aa) {
    vec2 edge = min(p, 1.0 - p);
    vec2 mask = smoothstep(vec2(PIXEL_GAP) - aa,
                           vec2(PIXEL_GAP) + aa, edge);
    return mask.x * mask.y;
}

float sampleActivation(vec2 cell, vec2 size) {
    if (any(lessThan(cell, vec2(0.0))) ||
        any(greaterThanEqual(cell, size))) {
        return 0.0;
    }

    ivec2 texSize = textureSize(u_image, 0);
    vec2 uv = (cell + 0.5) / size;
    ivec2 texel = clamp(ivec2(uv * vec2(texSize)), ivec2(0), texSize - ivec2(1));
    float lum = texelFetch(u_image, texel, 0).r;

    // Smooth activation (assumes dark = active in source; flip if inverted).
    return smoothstep(0.68, 0.32, lum);
}

void main() {
vec2 uv = v_texCoord;
    vec2 pixelCoord = uv * u_resolution;

    vec2 aspect = u_resolution / max(u_resolution.x, u_resolution.y);
    vec2 st = uv * aspect;

    // Polarizer / viewing-angle shading + subtle vignette
    vec2 centered = (uv - 0.5) * 2.0;
    float vignette = 1.0 - 0.12 * dot(centered, centered);
    float light = 0.97 + dot(st - aspect * 0.5, vec2(0.08, -0.12));

    // Fine, centered per-pixel grain (no 2x2 blockiness)
    float grain = (hash(gl_FragCoord.xy) - 0.5) * 0.08;

    // Single outer-edge falloff anchored to the quad boundary
    float pxEdge = min(
        min(pixelCoord.x, u_resolution.x - pixelCoord.x),
        min(pixelCoord.y, u_resolution.y - pixelCoord.y)
    );
    float edgeShade = mix(0.8, 1.0, smoothstep(0.0, max(BORDER_WIDTH * 2.5, 6.0), pxEdge));

    vec3 color = (u_colorBg * light * vignette + grain) * edgeShade;

    bool inside =
        pixelCoord.x >= BORDER_WIDTH &&
        pixelCoord.x < u_resolution.x - BORDER_WIDTH &&
        pixelCoord.y >= BORDER_WIDTH &&
        pixelCoord.y < u_resolution.y - BORDER_WIDTH;

    if (inside) {
        vec2 innerCoord = pixelCoord - vec2(BORDER_WIDTH);
        vec2 innerSize = max(u_resolution - vec2(2.0 * BORDER_WIDTH), vec2(1.0));

        vec2 cell = floor(innerCoord);
        vec2 cellFract = fract(innerCoord);
        vec2 aa = max(u_aaWidth, fwidth(innerCoord) * 0.75);

        // Parallax drop shadow from shifted cell coordinates
        vec2 shadowPos = innerCoord - SHADOW_OFFSET;
        vec2 shadowCell = floor(shadowPos);
        float shadowOn = sampleActivation(shadowCell, innerSize);
        float shadowMask = pixelMask(fract(shadowPos), aa);
        float shadowTerm = shadowMask * shadowOn;

        // Current pixel
        float pixelOn = sampleActivation(cell, innerSize);
        float mask = pixelMask(cellFract, aa);

        // Faint passive-matrix row/column crosstalk
        float rowBleed = sampleActivation(vec2(cell.x - 1.0, cell.y), innerSize) * 0.13;
        float colBleed = sampleActivation(vec2(cell.x, cell.y - 1.0), innerSize) * 0.02;
        float ghost = clamp(rowBleed + colBleed, 0.0, 0.08) * mask * (1.0 - pixelOn);

        // Subtle crosstalk as a light attenuation too (optional)
        color *= 1.0 - ghost * 0.9;

        // True multiplicative drop shadow on the backing/cavity layer
        float bgAtten = shadowTerm * 0.8 * (1.0 - pixelOn * mask * 0.35);
        vec3 shadowTint = mix(vec3(1.0), u_colorShadow, 0.6); // subtle tint, or just vec3(1.0)
        color *= mix(vec3(1.0), shadowTint, clamp(bgAtten, 0.0, 0.85));

        // Darker active LCD cells
        vec3 darkPixel = u_colorPixel * mix(1.0, 0.42, pixelOn);
        color = mix(color, darkPixel, clamp(mask * pixelOn * 1.15, 0.0, 1.0));

        // Shadow overlap on the active pixels themselves (still multiplicative)
        float pixelShadowAtten = shadowTerm * mask * pixelOn * 0.45;
        color *= mix(vec3(1.0), shadowTint * 0.7, clamp(pixelShadowAtten, 0.0, 0.75));

        // Subtle shadow overlap visible on the pixels themselves
        color = mix(color, u_colorShadow * 0.45, shadowTerm * mask * pixelOn * 0.40);
    }

    // Layered glass glare + Fresnel rim (using the same outer edge)
    vec2 minEdge = min(uv, 1.0 - uv);
    float edgeDist = min(minEdge.x, minEdge.y);
    float diagonal = dot(uv - 0.5, normalize(vec2(1.0, -0.65)));
    float broadGlare = (1.0 - smoothstep(0.05, 0.42, abs(diagonal - 0.10))) * 0.045;
    float tightGlare = (1.0 - smoothstep(0.01, 0.06, abs(diagonal - 0.14))) * 0.05;
    float fresnel = pow(1.0 - clamp(edgeDist * 10.0, 0.0, 1.0), 3.0) * 0.08;

    float reflection = (broadGlare + tightGlare) * (1.0 - smoothstep(0.10, 0.90, uv.x)) + fresnel;
    color = mix(color, vec3(1.0), reflection);

    color *= vec3(1.0, 0.992, 0.965);
    fragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}