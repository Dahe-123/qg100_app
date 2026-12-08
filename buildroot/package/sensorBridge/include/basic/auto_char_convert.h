/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_char_convert.h
创建作者:
创建日期:2020/11/28
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_CHAR_CONVERT_H_
#define _AUTO_CHAR_CONVERT_H_
#include "system_define.h"



class CharConvert {
public:
    /* Return code if invalid. (xxx_wctomb) */
#define RET_ILUNI      -1
/* Return code if output buffer is too small. (xxx_wctomb, xxx_reset) */
#define RET_TOOSMALL   -2

#define MAXLENGTH 256

    typedef u32 ucs4_t;
    typedef struct conv_struct* conv_t;
    /* State used by a conversion. 0 denotes the initial state. */
    typedef u32 state_t;

    typedef struct {
        u16 indx; /* index into big table */
        u16 used; /* bitmask of used entries */
    } Summary16;

    struct conv_struct {
        //struct loop_funcs lfuncs;
        /* Input (conversion multibyte -> unicode) */
        int iindex;
        //struct mbtowc_funcs ifuncs;
        state_t istate;
        /* Output (conversion unicode -> multibyte) */
        int oindex;
        //struct wctomb_funcs ofuncs;
        int oflags;
        state_t ostate;
        /* Operation flags */
        int transliterate;
        int discard_ilseq;
#ifndef LIBICONV_PLUG
        //struct iconv_fallbacks fallbacks;
        //struct iconv_hooks hooks;
#endif
    };

    CharConvert() {};
    ~CharConvert() {};
    static s32 Utf8ToUnicode(s8* utf8_str, u16* unicode_str, s32 unicode_str_size);
    static void Unicode32ToUtf8(u32* unistr, s64 slen, s8* utf8, s64 utf8_buf_size);
    static s32 Gb2312ToUtf8(s8 * dest_text, s32 dest_length, s8 * src_text, s32 src_length);
    static s32 Utf8ToGb2312(s8* gb2312_str, s32 len_gb2312, s8* utf8_str, s32 len_utf8);
private:
    static s32 Ucs4ToUtf8(s8* s, u32 uc, s32 n);
    static s32 Utf8ToUnicodeChar(s8* ch, s32* unicode);
    static s32 Gb2312_mbtowc(conv_t conv, ucs4_t* pwc, const s8* s, s32 n);
    static s32 Gb2312_wctomb(conv_t conv, s8* r, ucs4_t wc, s32 n);

    static u32 unicode32_text[MAXLENGTH];
    static u16 unicode16_text[MAXLENGTH];
    static const u16 gb2312_2uni_page21[831];
    static const u16 gb2312_2uni_page30[6768];
    static const u16 gb2312_2charset[7445];
    static const Summary16 gb2312_uni2indx_page00[70];
    static const Summary16 gb2312_uni2indx_page20[101];
    static const Summary16 gb2312_uni2indx_page30[35];
    static const Summary16 gb2312_uni2indx_page4e[1263];
    static const Summary16 gb2312_uni2indx_page9e[27];
    static const Summary16 gb2312_uni2indx_pageff[15];
};


#endif //_AUTO_CHAR_CONVERT_H_