SET(SOURCES screens/ui_Ana_Ekran.c
    screens/ui_Islem_Ekrani.c
    screens/ui_Onay_Ekrani.c
    screens/ui_Hata_Ekrani.c
    ui.c
    components/ui_comp_hook.c
    ui_helpers.c
    ui_events.c
    images/ui_img_img_bg_1_png.c
    images/ui_img_img_bg_1_png.c
    images/ui_img_ok_png.c
    images/ui_img_fail_png.c
    images/ui_img_298194403.c
    images/ui_img_19354204.c
    images/ui_img_ikev2_png.c
    images/ui_img_604414329.c
    images/ui_img_link_50_png.c
    images/ui_img_logo2_png.c
    images/ui_img_tempsnip2_png.c
    fonts/ui_font_Big_Number.c
    fonts/ui_font_Bold_Font.c
    fonts/ui_font_Font2.c)

add_library(ui ${SOURCES})
