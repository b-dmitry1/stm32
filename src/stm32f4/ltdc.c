#include "board.h"
#include "ltdc.h"

#ifdef STM32F429_439xx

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

static struct
{
	unsigned int h_start;
	unsigned int v_start;
	unsigned int screen_w;
	unsigned int screen_h;
	unsigned int l2_w;
	unsigned int l2_h;
	unsigned int l2_base_addr;
} ltdc_state;

void ltdc_set_palette_reg(int index, unsigned int rgb)
{
	unsigned int entry = (((unsigned int)index & 0xFFUL) << 24) | (rgb & 0x00FFFFFFUL);

	LTDC_Layer1->CLUTWR = entry;
	LTDC_Layer2->CLUTWR = entry;
}

void ltdc_set_palette(const unsigned int *palette, int count)
{
	if (!palette || count <= 0)
		return;
	if (count > 256)
		count = 256;

	uint32_t cr1 = LTDC_Layer1->CR;
	uint32_t cr2 = LTDC_Layer2->CR;
	LTDC_Layer1->CR = cr1 & ~LTDC_LxCR_LEN;
	LTDC_Layer2->CR = cr2 & ~LTDC_LxCR_LEN;

	for (int i = 0; i < count; i++)
	{
		unsigned int entry = ((unsigned int)i << 24) | (palette[i] & 0x00FFFFFFUL);
		LTDC_Layer1->CLUTWR = entry;
		LTDC_Layer2->CLUTWR = entry;
	}

	LTDC_Layer1->CR = cr1;
	LTDC_Layer2->CR = cr2;
	LTDC->SRCR = LTDC_SRCR_VBR;
}

void ltdc_init(const videomode_t *mode, unsigned int base_address)
{
#ifdef STM32F429_439xx
	RCC->APB2ENR |= RCC_APB2ENR_LTDCEN;
	(void)RCC->APB2ENR;
#else
	RCC->APB3ENR |= RCC_APB3ENR_LTDCEN;
	(void)RCC->APB3ENR;
#endif

	LTDC->GCR = 0;

	unsigned int bpp;

	switch (mode->flags & 0x07UL)
	{
		case VMODE_ARGB8888: bpp = 4; break;
		case VMODE_RGB888:   bpp = 3; break;
		case VMODE_RGB565:
		case VMODE_ARGB1555:
		case VMODE_ARGB4444: bpp = 2; break;
		default:             bpp = 1; break;
	}

	ltdc_state.h_start = mode->hsync_width + mode->h_back;
	ltdc_state.v_start = mode->vsync_width + mode->v_back;
	ltdc_state.screen_w = mode->h_active;
	ltdc_state.screen_h = mode->v_active;
	ltdc_state.l2_w = 0;
	ltdc_state.l2_h = 0;
	ltdc_state.l2_base_addr = 0;

	uint32_t h_end = ltdc_state.h_start + mode->h_active - 1U;
	uint32_t v_end = ltdc_state.v_start + mode->v_active - 1U;

	LTDC->SSCR = ((unsigned int)(mode->hsync_width - 1U) << 16) | (mode->vsync_width - 1U);
	LTDC->BPCR = ((unsigned int)(ltdc_state.h_start - 1U) << 16) | (ltdc_state.v_start - 1U);
	LTDC->AWCR = (h_end << 16) | v_end;
	LTDC->TWCR = ((h_end + mode->h_front) << 16) | (v_end + mode->v_front);
	LTDC->BCCR = 0;

	LTDC_Layer1->WHPCR = ltdc_state.h_start | (h_end << 16);
	LTDC_Layer1->WVPCR = ltdc_state.v_start | (v_end << 16);
	LTDC_Layer1->PFCR = mode->flags & 0x07UL;
	LTDC_Layer1->CFBAR = base_address;
	unsigned int line_len = (unsigned int)mode->h_active * bpp;
	LTDC_Layer1->CFBLR = (line_len << 16) | (line_len + 3U);
	LTDC_Layer1->CFBLNR = mode->v_active;
	LTDC_Layer1->CACR = 255U;
	LTDC_Layer1->CR = ((mode->flags & VMODE_PALETTE) ? LTDC_LxCR_CLUTEN : 0UL) | LTDC_LxCR_LEN;

	LTDC_Layer2->CR = 0;

	LTDC->SRCR = LTDC_SRCR_IMR;

	uint32_t gcr_flags = mode->flags & (VMODE_HSYNC_HIGH | VMODE_VSYNC_HIGH | VMODE_DE_HIGH | VMODE_DCLK_INV | VMODE_DITHER);
	LTDC->GCR = gcr_flags | LTDC_GCR_LTDCEN;
}

void ltdc_layer2_set_image(unsigned int image_addr, unsigned int width, unsigned int height, unsigned int transparent_rgb)
{
	ltdc_state.l2_base_addr = image_addr;
	ltdc_state.l2_w = width;
	ltdc_state.l2_h = height;

	LTDC_Layer2->PFCR = VMODE_256COLOR;
	LTDC_Layer2->CFBAR = image_addr;
	LTDC_Layer2->CFBLR = ((unsigned int)width << 16) | (width + 3U);
	LTDC_Layer2->CFBLNR = height;
	LTDC_Layer2->CACR = 255U;

	LTDC_Layer2->CKCR = transparent_rgb & 0x00FFFFFFUL;

	LTDC_Layer2->BFCR = (4UL << LTDC_LxBFCR_BF1_Pos) | (5UL << LTDC_LxBFCR_BF2_Pos);

	LTDC_Layer2->CR = LTDC_LxCR_CLUTEN | LTDC_LxCR_COLKEN;
}

void ltdc_layer2_move(int x, int y, int visible)
{
	if (!visible || ltdc_state.l2_w == 0 || ltdc_state.l2_h == 0)
	{
		LTDC_Layer2->CR &= ~LTDC_LxCR_LEN;
		LTDC->SRCR = LTDC_SRCR_VBR;
		return;
	}

	if (x >= (int)ltdc_state.screen_w || y >= (int)ltdc_state.screen_h ||
	    (x + (int)ltdc_state.l2_w) <= 0 || (y + (int)ltdc_state.l2_h) <= 0)
	{
		LTDC_Layer2->CR &= ~LTDC_LxCR_LEN;
		LTDC->SRCR = LTDC_SRCR_VBR;
		return;
	}

	int x0 = x;
	int y0 = y;
	int x1 = x + (int)ltdc_state.l2_w - 1;
	int y1 = y + (int)ltdc_state.l2_h - 1;

	unsigned int addr_offset = 0;
	if (x0 < 0)
	{
		addr_offset += (unsigned int)(-x0);
		x0 = 0;
	}
	if (y0 < 0)
	{
		addr_offset += (unsigned int)(-y0) * (unsigned int)ltdc_state.l2_w;
		y0 = 0;
	}

	if (x1 >= (int)ltdc_state.screen_w)
		x1 = (int)ltdc_state.screen_w - 1;
	if (y1 >= (int)ltdc_state.screen_h)
		y1 = (int)ltdc_state.screen_h - 1;

	uint32_t win_x0 = (unsigned int)ltdc_state.h_start + (unsigned int)x0;
	uint32_t win_x1 = (unsigned int)ltdc_state.h_start + (unsigned int)x1;
	uint32_t win_y0 = (unsigned int)ltdc_state.v_start + (unsigned int)y0;
	uint32_t win_y1 = (unsigned int)ltdc_state.v_start + (unsigned int)y1;

	LTDC_Layer2->WHPCR = win_x0 | (win_x1 << 16);
	LTDC_Layer2->WVPCR = win_y0 | (win_y1 << 16);

	unsigned int visible_w = (unsigned int)(x1 - x0 + 1);
	unsigned int visible_h = (unsigned int)(y1 - y0 + 1);

	LTDC_Layer2->CFBAR = ltdc_state.l2_base_addr + addr_offset;
	LTDC_Layer2->CFBLR = ((unsigned int)ltdc_state.l2_w << 16) | (visible_w + 3U);
	LTDC_Layer2->CFBLNR = visible_h;

	LTDC_Layer2->CR |= LTDC_LxCR_LEN;

	LTDC->SRCR = LTDC_SRCR_VBR;
}

#endif
