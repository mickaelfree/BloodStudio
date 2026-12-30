// SPDX-License-Identifier: GPL-3.0-only
// One process per render. No file names, URLs or fonts supplied by the caller.
#include <png.h>
#include <pango/pangocairo.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <zlib.h>

static uint8_t *input;
static uint32_t width, height;

static uint32_t be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

int32_t bs_photo_decode(const uint8_t *data, size_t len) {
    g_clear_pointer(&input, g_free);
    width = height = 0;
    if (!data || len < 45 || len > 16777216 || png_sig_cmp(data, 0, 8)) return 0;
    // Keep only structural chunks. Do not inflate embedded profiles, text
    // or thumbnails, and reject animations rather than silently taking frame 1.
    g_autoptr(GByteArray) image = g_byte_array_sized_new(len);
    g_byte_array_append(image, data, 8);
    size_t i = 8;
    unsigned chunks = 0;
    gboolean ended = FALSE, pixels = FALSE, after = FALSE;
    while (len - i >= 12) {
        uint32_t n = be32(data + i);
        const uint8_t *tag = data + i + 4;
        if (++chunks > 16384 || n > len - i - 12 || crc32(0, tag, n+4) != be32(tag+4+n)) return 0;
        for (int j=0; j<4; j++) if (!g_ascii_isalpha(tag[j])) return 0;
        if (i == 8) {
            if (memcmp(tag,"IHDR",4) || n != 13) return 0;
            uint32_t w = be32(tag+4), h = be32(tag+8);
            if (!w || !h || w > 16384 || h > 16384 || w*h > 16777216) return 0;
        } else if (!memcmp(tag,"IDAT",4)) {
            if (after) return 0;
            pixels = TRUE;
        } else if (!memcmp(tag,"IEND",4)) {
            if (n || !pixels || len-i != 12) return 0;
            ended = TRUE;
        } else {
            if (pixels) after = TRUE;
            if (memcmp(tag,"PLTE",4) && memcmp(tag,"tRNS",4)) {
                if (!(tag[0]&32) || !memcmp(tag,"acTL",4) || !memcmp(tag,"fcTL",4) ||
                    !memcmp(tag,"fdAT",4)) return 0;
                i += 12+n;
                continue;
            }
            if (pixels || n > 768) return 0;
        }
        g_byte_array_append(image, data+i, n+12);
        i += n+12;
    }
    if (!ended) return 0;
    png_image png = { .version = PNG_IMAGE_VERSION };
    if (!png_image_begin_read_from_memory(&png,image->data,image->len)) {
        png_image_free(&png);
        return 0;
    }
    png.format = PNG_FORMAT_RGBA;
    uint8_t *rgba = g_try_malloc(PNG_IMAGE_SIZE(png));
    if (!rgba || !png_image_finish_read(&png,NULL,rgba,0,NULL) || png.warning_or_error != 0) {
        png_image_free(&png);
        g_free(rgba);
        return 0;
    }
    width = png.width;
    height = png.height;
    png_image_free(&png);
    // Flatten transparency against a dark navy canvas. Never expose hidden RGB.
    for (size_t j=0; j<4u*width*height; j+=4) {
        unsigned a=rgba[j+3];
        if (a == 255) continue;
        const unsigned bg[3] = {13,20,36};
        for (int k=0; k<3; k++) rgba[j+k]=(rgba[j+k]*a+bg[k]*(255-a)+127)/255;
        rgba[j+3]=255;
    }
    input=rgba;
    return (int32_t)width;
}

int32_t bs_photo_height(void) { return (int32_t)height; }

int32_t bs_photo_row(int32_t y, uint8_t *out, size_t n) {
    if (!input || !out || y < 0 || (uint32_t)y >= height || n != 4*width) return 0;
    memcpy(out, input + (size_t)y*n, n);
    return 1;
}

// Render plain UTF-8 through the desktop font stack. Pango markup is disabled.
static gboolean caption(uint8_t *rgba, int w, int h, const uint8_t *title, size_t n) {
    if (!n) return TRUE;
    if (!title || n>80 || !g_utf8_validate((const char *)title,n,NULL)) return FALSE;
    const char *end=(const char *)title+n;
    for (const char *p=(const char *)title; p<end; p=g_utf8_next_char(p)) {
        gunichar c=g_utf8_get_char(p);
        if ((!g_unichar_isprint(c) && c!=0x200c && c!=0x200d) || c==0x2028 || c==0x2029) return FALSE;
    }
    cairo_surface_t *surface=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);
    cairo_t *cr=cairo_create(surface);
    if (cairo_status(cr)!=CAIRO_STATUS_SUCCESS) {
        cairo_destroy(cr);
        cairo_surface_destroy(surface);
        return FALSE;
    }
    uint32_t *pixels=(uint32_t *)cairo_image_surface_get_data(surface);
    for (int i=0; i<w*h; i++) pixels[i]=(rgba[4*i]<<16)|(rgba[4*i+1]<<8)|rgba[4*i+2];
    cairo_surface_mark_dirty(surface);
    PangoLayout *layout=pango_cairo_create_layout(cr);
    PangoFontDescription *font=pango_font_description_from_string("Sans Heavy");
    pango_font_description_set_absolute_size(font,200*PANGO_SCALE);
    pango_layout_set_font_description(layout,font);
    pango_layout_set_text(layout,(const char *)title,(int)n);
    PangoRectangle ink;
    pango_layout_get_pixel_extents(layout,&ink,NULL);
    gboolean ok=ink.width>0 && ink.height>0;
    if (ok) {
        double scale=MIN(0.86*w/ink.width,0.19*h/ink.height);
        cairo_translate(cr,0.5*w-scale*(ink.x+0.5*ink.width),0.90*h-scale*(ink.y+ink.height));
        cairo_scale(cr,scale,scale);
        cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);
        cairo_save(cr);
        cairo_translate(cr,0,9);
        pango_cairo_layout_path(cr,layout);
        cairo_set_source_rgba(cr,0.01,0.02,0.05,0.65);
        cairo_set_line_width(cr,23);
        cairo_stroke_preserve(cr);
        cairo_fill(cr);
        cairo_restore(cr);
        pango_cairo_layout_path(cr,layout);
        cairo_set_line_width(cr,16);
        cairo_set_source_rgb(cr,0.03,0.045,0.09);
        cairo_stroke_preserve(cr);
        cairo_pattern_t *fill=cairo_pattern_create_linear(0,ink.y,0,ink.y+ink.height);
        cairo_pattern_add_color_stop_rgb(fill,0,1.0,1.0,1.0);
        cairo_pattern_add_color_stop_rgb(fill,0.62,1.0,0.94,0.51);
        cairo_pattern_add_color_stop_rgb(fill,1,1.0,0.64,0.09);
        cairo_set_source(cr,fill);
        cairo_fill(cr);
        cairo_pattern_destroy(fill);
        cairo_surface_flush(surface);
        ok=cairo_status(cr)==CAIRO_STATUS_SUCCESS && cairo_surface_status(surface)==CAIRO_STATUS_SUCCESS;
        for (int i=0; i<w*h; i++) {
            rgba[4*i]=(uint8_t)(pixels[i]>>16);
            rgba[4*i+1]=(uint8_t)(pixels[i]>>8);
            rgba[4*i+2]=(uint8_t)pixels[i];
        }
    }
    pango_font_description_free(font);
    g_object_unref(layout);
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    return ok;
}

int32_t bs_photo_encode(const uint8_t *data,size_t len,int32_t w,int32_t h,
                        const uint8_t *title,size_t n) {
    g_clear_pointer(&input,g_free);
    if (!data || !((w==1920 && h==1080) || (w==512 && h==512) ||
                   (w==384 && h==216) || (w==256 && h==256)) || len!=(size_t)w*h*4) return 0;
    g_autofree uint8_t *copy = n ? g_memdup2(data,len) : NULL;
    if (!caption(copy,w,h,title,n)) return 0;
    png_image png = { .version = PNG_IMAGE_VERSION, .width = w, .height = h, .format = PNG_FORMAT_RGBA };
    int ok=png_image_write_to_stdio(&png,stdout,0,n ? copy : data,0,NULL);
    png_image_free(&png);
    return ok && fflush(stdout)==0;
}
