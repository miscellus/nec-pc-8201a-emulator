#version 300 es
precision mediump float;

in vec2 v_texCoord;
out vec4 fragColor;

uniform sampler2D u_image;
uniform vec2 u_resolution;
uniform vec2 u_aaWidth;
uniform vec3 u_colorBg;
uniform vec3 u_colorPixel;
uniform vec3 u_colorShadow;

const float PIXEL_GAP = 0.10;
const vec2 SHADOW_OFFSET = vec2(0.20, 0.25);
const float BORDER_WIDTH = 2.0;
const float CONTRAST = 1.0;
const float BRIGHTNESS = 0.0;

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

float getPixelMask(vec2 f, vec2 aa) {
    vec2 lo = smoothstep(vec2(PIXEL_GAP) - aa,
                         vec2(PIXEL_GAP) + aa, f);
    vec2 hi = smoothstep(vec2(PIXEL_GAP) - aa,
                         vec2(PIXEL_GAP) + aa, 1.0 - f);
    return lo.x * lo.y * hi.x * hi.y;
}

float sampleActive(vec2 cell, vec2 size) {
    if (any(lessThan(cell, vec2(0.0))) ||
        any(greaterThanEqual(cell, size))) {
        return 0.0;
    }

    ivec2 texSize = textureSize(u_image, 0);
    vec2 uv = (cell + 0.5) / size;
    ivec2 texel = ivec2(floor(uv * vec2(texSize)));
    texel = clamp(texel, ivec2(0), texSize - ivec2(1));

    float r = texelFetch(u_image, texel, 0).r;
    return 1.0 - step(0.52, r);
}

void main() {
    vec2 uv = v_texCoord;
    vec2 pixelCoord = uv * u_resolution;

    // Normalized aspect rect where largest axis == 1.0
    vec2 ar = u_resolution / max(u_resolution.x, u_resolution.y);
    vec2 st = uv * ar;

    // Uniform border vignette in aspect-corrected space
    float edgeDist = min(min(st.x, ar.x - st.x), min(st.y, ar.y - st.y));
    float edgeFalloff = smoothstep(0.0, 0.01, edgeDist);

    // Center lighting around ar * 0.5 instead of 0.5
    float light = 0.96 + dot(st - ar * 0.5, vec2(0.10, -0.10));
    vec3 color = u_colorBg * light * mix(0.8, 1.0, edgeFalloff);

    // Keep the surface texture subtle; strong noise tends to look digital.
    color += hash(gl_FragCoord.xy) * 0.08;

    if (pixelCoord.x >= BORDER_WIDTH &&
        pixelCoord.x < u_resolution.x - BORDER_WIDTH &&
        pixelCoord.y >= BORDER_WIDTH &&
        pixelCoord.y < u_resolution.y - BORDER_WIDTH) {

        vec2 innerCoord = pixelCoord - vec2(BORDER_WIDTH);
        vec2 innerSize = u_resolution - vec2(2.0 * BORDER_WIDTH);

        vec2 cell = floor(innerCoord);
        vec2 cellFract = fract(innerCoord);

        float pixelActive = sampleActive(cell, innerSize);

        vec2 shadowCoord = innerCoord - SHADOW_OFFSET;
        vec2 shadowCell = floor(shadowCoord);
        float shadowActive = sampleActive(shadowCell, innerSize);
        float shadowMask = getPixelMask(fract(shadowCoord), u_aaWidth);

        float pixelMask = getPixelMask(cellFract, u_aaWidth);

        color = mix(color, u_colorShadow, shadowMask * shadowActive * 0.72);
        color = mix(color, u_colorPixel, pixelMask * pixelActive);
    }

    // Broad, low-intensity reflection across the display surface.
    float diagonal = dot(uv - 0.5, normalize(vec2(1.0, -0.65)));
    float reflectionBand =
        1.0 - smoothstep(0.025, 0.20, abs(diagonal - 0.08));
    float reflection = reflectionBand * (1.0 - smoothstep(0.15, 0.85, uv.x));
    color = mix(color, vec3(1.0), reflection * 0.075);

    color *= vec3(1.0, 0.99, 0.96);
    color = (color - 0.5) * CONTRAST + 0.5 + BRIGHTNESS;
    fragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
