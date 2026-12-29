/* sky_procedural_styles.c: see sky_procedural_styles.h.
 *
 * The order and the names are the developer panel's as well, and its test checks that they agree,
 * so a style is added at the end and never renamed in place.
 *
 * The bodies are kept clear of the bottom twelve degrees or so wherever the style allows it. When
 * the level's fog colour is known the sky starts from that colour at the horizon and is only its
 * own colours above that band, so a sun set lower than that would be painted mostly in fog.
 */
#include "sky_procedural_styles.h"

#include <stddef.h>
#include <stdint.h>

static const sky_style_t STYLES[] = {
    {
        .name = "Clear day",
        .zenith = 0x2B66C4u, .horizon = 0xB4D2EEu, .gradient_power = 0.55f,
        .cloud_lit = 0xFFFFFFu, .cloud_shade = 0xB8C3D3u, .cloud_cover = 0.38f,
        .cloud_scale = 1.1f, .cloud_softness = 0.10f, .cloud_sunlit = 0.3f,
        .body = {
            { .kind = SKY_BODY_SUN, .colour = 0xFFFDF2u, .glow = 0xFFF0D0u, .radius_deg = 2.0f,
              .elevation_min_deg = 40.0f, .elevation_max_deg = 62.0f, .glow_strength = 0.35f,
              .glow_width_deg = 7.0f },
        },
    },
    {
        .name = "Golden hour",
        .zenith = 0x3A5E9Eu, .horizon = 0xF2C07Eu, .gradient_power = 0.6f,
        .cloud_lit = 0xFFDDA8u, .cloud_shade = 0x8E7F92u, .cloud_cover = 0.32f,
        .cloud_scale = 1.2f, .cloud_softness = 0.10f, .cloud_sunlit = 0.6f,
        .body = {
            { .kind = SKY_BODY_SUN, .colour = 0xFFEFC0u, .glow = 0xFFB050u, .radius_deg = 2.0f,
              .elevation_min_deg = 13.0f, .elevation_max_deg = 19.0f, .glow_strength = 0.6f,
              .glow_width_deg = 12.0f },
        },
    },
    {
        .name = "Sunset",
        .zenith = 0x24275Au, .horizon = 0xF26E36u, .gradient_power = 0.5f,
        .cloud_lit = 0xFF9068u, .cloud_shade = 0x4E3058u, .cloud_cover = 0.42f,
        .cloud_scale = 1.0f, .cloud_softness = 0.12f, .cloud_sunlit = 0.8f,
        .body = {
            { .kind = SKY_BODY_SUN, .colour = 0xFFD890u, .glow = 0xFF5A20u, .radius_deg = 2.6f,
              .elevation_min_deg = 8.0f, .elevation_max_deg = 11.0f, .glow_strength = 0.8f,
              .glow_width_deg = 18.0f },
        },
    },
    {
        .name = "Starry night",
        .zenith = 0x02040Cu, .horizon = 0x132241u, .gradient_power = 0.45f,
        .cloud_lit = 0x2A3248u, .cloud_shade = 0x0E121Cu, .cloud_cover = 0.14f,
        .cloud_scale = 1.3f, .cloud_softness = 0.14f, .cloud_sunlit = 0.4f,
        .star_density = 0.6f, .star_brightness = 1.0f,
        .body = {
            { .kind = SKY_BODY_MOON, .colour = 0xEAE7DCu, .glow = 0x40568Au, .radius_deg = 3.0f,
              .elevation_min_deg = 30.0f, .elevation_max_deg = 55.0f, .glow_strength = 0.18f,
              .glow_width_deg = 9.0f, .light_deg = 35.0f },
        },
    },
    {
        .name = "Overcast",
        .zenith = 0x868D96u, .horizon = 0xB5BAC0u, .gradient_power = 0.8f,
        .cloud_lit = 0xD4D7DCu, .cloud_shade = 0x737A84u, .cloud_cover = 0.95f,
        .cloud_scale = 0.9f, .cloud_softness = 0.25f, .cloud_sunlit = 0.5f,
        .body = {
            { .kind = SKY_BODY_GLOW, .glow = 0xFFFCEEu, .elevation_min_deg = 35.0f,
              .elevation_max_deg = 55.0f, .glow_strength = 0.14f, .glow_width_deg = 20.0f },
        },
    },
    {
        .name = "Storm clouds",
        .zenith = 0x30343Cu, .horizon = 0x5A606Au, .gradient_power = 0.7f,
        .cloud_lit = 0x8A909Au, .cloud_shade = 0x24272Eu, .cloud_cover = 1.0f,
        .cloud_scale = 0.75f, .cloud_softness = 0.30f, .cloud_sunlit = 0.6f,
        .body = {
            { .kind = SKY_BODY_GLOW, .glow = 0x8C98B0u, .elevation_min_deg = 25.0f,
              .elevation_max_deg = 45.0f, .glow_strength = 0.08f, .glow_width_deg = 25.0f },
        },
    },
    {
        .name = "Twin suns",
        .zenith = 0x7AAADAu, .horizon = 0xF2E6C6u, .gradient_power = 0.75f,
        .cloud_lit = 0xFFFFFFu, .cloud_shade = 0xE2DACAu, .cloud_cover = 0.12f,
        .cloud_scale = 1.4f, .cloud_softness = 0.10f, .cloud_sunlit = 0.3f,
        .body = {
            { .kind = SKY_BODY_SUN, .colour = 0xFFFCE8u, .glow = 0xFFF0C0u, .radius_deg = 2.6f,
              .elevation_min_deg = 28.0f, .elevation_max_deg = 48.0f, .glow_strength = 0.22f,
              .glow_width_deg = 6.0f },
            { .kind = SKY_BODY_SUN, .colour = 0xFF9A30u, .glow = 0xFFA860u, .radius_deg = 2.4f,
              .elevation_min_deg = 22.0f, .elevation_max_deg = 41.0f,
              .azimuth_offset_deg = 10.0f, .glow_strength = 0.16f, .glow_width_deg = 5.0f },
        },
    },
    {
        .name = "Alien dusk",
        .zenith = 0x2A1050u, .horizon = 0x2C9E96u, .gradient_power = 0.55f,
        .cloud_lit = 0xB878C8u, .cloud_shade = 0x3A2052u, .cloud_cover = 0.2f,
        .cloud_scale = 1.2f, .cloud_softness = 0.12f, .cloud_sunlit = 0.5f,
        .star_density = 0.3f, .star_brightness = 0.6f,
        .body = {
            { .kind = SKY_BODY_PLANET, .colour = 0xD09468u, .accent = 0x6AB4AEu,
              .glow = 0x8ADCF0u, .radius_deg = 11.0f, .elevation_min_deg = 22.0f,
              .elevation_max_deg = 28.0f, .glow_strength = 0.12f, .glow_width_deg = 5.0f,
              .light_deg = 70.0f },
            { .kind = SKY_BODY_MOON, .colour = 0xDCD2F2u, .glow = 0x6A5AA0u, .radius_deg = 2.4f,
              .elevation_min_deg = 40.0f, .elevation_max_deg = 52.0f,
              .azimuth_offset_deg = 38.0f, .glow_strength = 0.06f, .glow_width_deg = 6.0f,
              .light_deg = 60.0f },
        },
    },
};

uint32_t sky_procedural_style_table_count(void)
{
    return (uint32_t)(sizeof STYLES / sizeof STYLES[0]);
}

const sky_style_t *sky_procedural_style_entry(uint32_t style)
{
    if (style == 0u || style > sky_procedural_style_table_count()) {
        return NULL;
    }
    return &STYLES[style - 1u];
}
