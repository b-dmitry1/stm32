#include "stm32h7xx.h"
#include "board.h"

const videomode_t vga640x480x8 =
{
	96, 48, 640, 16,
	2, 33, 480, 10,
	VMODE_256COLOR | VMODE_PALETTE
};

const videomode_t vga800x480x8 =
{
	48, 40, 800, 40,
	3, 29, 480, 13,
	VMODE_256COLOR | VMODE_PALETTE
};

const videomode_t vga320x480x8 =
{
	96 / 2, 48 / 2, 640 / 2, 16 / 2,
	2, 33, 480, 10,
	VMODE_256COLOR | VMODE_PALETTE
};

const videomode_t vga640x400x8 =
{
	96, 48, 640, 16,
	2, 35, 400, 12,
	VMODE_256COLOR | VMODE_PALETTE
};

void ltdc_set_palette_reg(int index, int rgb)
{
	LTDC_Layer1->CLUTWR = ((index & 0xFF) << 24u) | (rgb & 0xFFFFFFu);
}

void ltdc_init(const videomode_t *mode, unsigned int base_address)
{
	RCC->APB3ENR |= RCC_APB3ENR_LTDCEN;

	LTDC->SSCR = ((mode->hsync_width - 1) << 16ul) + (mode->vsync_width - 1);
	LTDC->BPCR = ((mode->hsync_width + mode->h_back - 1) << 16ul) + (mode->vsync_width + mode->v_back - 1);
	LTDC->AWCR = ((mode->hsync_width + mode->h_back + mode->h_active - 1) << 16ul) + (mode->vsync_width + mode->v_back + mode->v_active - 1);
	LTDC->TWCR = ((mode->hsync_width + mode->h_back + mode->h_active + mode->h_front - 1) << 16ul) + (mode->vsync_width + mode->v_back + mode->v_active + mode->v_front - 1);
	LTDC->BCCR = 0;

	LTDC_Layer1->WHPCR = (mode->hsync_width + mode->h_back) | ((mode->hsync_width + mode->h_back + mode->h_active - 1) << 16ul);
	LTDC_Layer1->WVPCR = (mode->vsync_width + mode->v_back) | ((mode->vsync_width + mode->v_back + mode->v_active - 1) << 16ul);
	LTDC_Layer1->PFCR = mode->flags & 0x07;
	LTDC_Layer1->CFBAR = base_address;
	LTDC_Layer1->CFBLR = (mode->h_active << 16ul) | (mode->h_active + 7);
	LTDC_Layer1->CFBLNR = mode->v_active;
	LTDC_Layer1->CR |= (mode->flags & VMODE_PALETTE) | 0x01;

	LTDC->SRCR |= 1;

	LTDC->GCR = (mode->flags & 0xF0000000u) | 0x2220u;

	LTDC->GCR = (mode->flags & 0xF0000000u) | 0x2221u;
}
