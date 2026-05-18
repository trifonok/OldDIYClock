#include "sys.h"
#include "life.h"
#include "display.h"
#include "fonts.h"

#define BITS_PER_TYPE (sizeof(uint8_t) * 8)
#define FIELD_WIDTH 40
#define FIELD_WIDTH_PER_TYPE (FIELD_WIDTH / BITS_PER_TYPE)
#define FIELD_HEIGHT 35
#define FIELD_CAPACITY ( FIELD_HEIGHT * FIELD_WIDTH_PER_TYPE )
#define SCREEN_HEIGHT 7

uint8_t xdata field1[FIELD_CAPACITY];
uint8_t xdata field2[FIELD_CAPACITY];
uint8_t xdata viewBuffer[DISPLAYSIZE];
uint8_t xdata * pCurrentField = field1, * pNextField = field2;

int xdata view_history[4] = { 0, 0, 0, 0 };
unsigned int move = 33;
int8_t configuration = 0; 

uint8_t viewX = FIELD_WIDTH / 2 - 5;
uint8_t viewY = FIELD_HEIGHT / 2 - 1;

void debugNumber(int nb)
{
	int multiplier = 1000;
	int i = 0, digit;
	uint8_t xdata * pdisp = viewBuffer;
	
	if (nb >= 10000)
		nb %= 10000;
	
	do
	{
		digit = nb / multiplier;
		nb %= multiplier;
		
		for (i = 0; i < 4; i++)
			*(pdisp++) = num_font2[4 * digit + i];
		
		*(pdisp++) = 0;
		
		multiplier /= 10;
	}
	while (multiplier > 0);
}

uint8_t get_f(uint8_t xdata * pField, int8_t x, int8_t y)
{
	uint8_t tmp, mask;
	
	if (x < 0)
		x += FIELD_WIDTH;
	else if (x >= FIELD_WIDTH)
		x -= FIELD_WIDTH;
	
	if (y < 0)
		y += FIELD_HEIGHT;
	else if (y >= FIELD_HEIGHT)
		y -= FIELD_HEIGHT;
	
	tmp = pField[((int)y * FIELD_WIDTH + x) / BITS_PER_TYPE];
	mask = 1 << (x % BITS_PER_TYPE);
	return (tmp & mask) != 0;
}

uint8_t get(int8_t x, int8_t y)
{
	return get_f(pCurrentField, x, y);
}

void set_f(uint8_t xdata * pField, int8_t x, int8_t y, uint8_t value)
{
	uint8_t xdata * const pCell = pField + ((int)y * FIELD_WIDTH + x) / BITS_PER_TYPE;
	const uint8_t mask = 1 << (x % BITS_PER_TYPE);
	
	if (value)
		(*pCell) |= mask;
	else
		(*pCell) &= ~mask;
}

void set(int8_t x, int8_t y, uint8_t value)
{
	set_f(pCurrentField, x, y, value);
}

int popcount(uint8_t x)
{
	int count;
	for (count = 0; x; count++)
		x &= x - 1;
	return count;
}

void searchView(uint8_t* px, uint8_t* py)
{
	int max = 0;
	int current = 0;
	uint8_t y, x, dy;
	
	for (y = 0; y < FIELD_HEIGHT - FIELD_HEIGHT % SCREEN_HEIGHT; y += SCREEN_HEIGHT)
		for (x = 0; x < FIELD_WIDTH_PER_TYPE; x++)
		{
			current = 0;
			for (dy = 0; dy < SCREEN_HEIGHT; dy++)
				current += popcount(pCurrentField[(y + dy) * FIELD_WIDTH_PER_TYPE + x]);

			if (current > max)
			{
				*py = y;
				*px = x * BITS_PER_TYPE;
				max = current;
			}
		}
	if ((*px) > 7)	
		(*px) -= 8;	
}

int lifeNext()
{
	int totalCells = 0;
	int8_t x, y;
	uint8_t xdata * tmp;

	for (y = 0; y < FIELD_HEIGHT; y++)
		for (x = 0; x < FIELD_WIDTH; x++)
		{
			const uint8_t sum =
				get(x - 1, y - 1) +
				get(x, y - 1) +
				get(x + 1, y - 1) +
				get(x - 1, y) +
				get(x + 1, y) +
				get(x - 1, y + 1) +
				get(x, y + 1) +
				get(x + 1, y + 1);

			const uint8_t alive = (sum == 3) || ((sum == 2) && get(x, y));
			set_f(pNextField, x, y, alive);
			totalCells += alive;
		}

	tmp = pCurrentField;
	pCurrentField = pNextField;
	pNextField = tmp;

	return totalCells;
}

int render()
{
	int cells = 0;
	int i, j;
	uint8_t result, currentCol;
	
	for (i = 0; i < DISPLAYSIZE; i++)
	{
		currentCol = 0;
		for (j = 0; j < SCREEN_HEIGHT; j++)
			{
				result = get(viewX + i, viewY + j);
				currentCol |= (result << j);
				cells += result;
			}
		viewBuffer[i] = currentCol;
	}
	return cells;
}

void lifeInit()
{
	uint8_t xdata * pField = field1;
	int i;
	
	for (i = 0; i < 4; i++)
	{
		view_history[i] = 0;
	}
	
	for (i = 0; i < FIELD_CAPACITY; i++)
		field1[i] = field2[i] = 0;
	
	pCurrentField = field1;
	pNextField = field2;

	move = 33;
	
	switch (configuration)
	{
		default:
			configuration = 0;
			// fall through to 0
		
		case 0:
			// glider
			pField++;
			*pField = 0x04; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x05; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x06;
			break;
		
		case 1:
			// r
			pField++;
			*pField = 0x03; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x06; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x02;
			move = 680;
			break;
			
		case 2:
			// Lightweight spaceship
			pField++;
			*pField = 0x12; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x01; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x11; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x0F;
			break;
		
		case 3:
			// switch engine 
			pField += FIELD_WIDTH_PER_TYPE + 1;
			*pField = 0x1d; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x10; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x03; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x0d; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x15;
			move = 1060;
			break;

		case 4:
			// galaxy
			pField += FIELD_WIDTH_PER_TYPE * (SCREEN_HEIGHT - 1);
			*(pField++) = 0x80; *pField = 0xdf; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x80; *pField = 0xdf; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x00; *pField = 0xc0; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x80; *pField = 0xc1; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x80; *pField = 0xc1; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x80; *pField = 0xc1; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x80; *pField = 0x01; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x80; *pField = 0xfd; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x80; *pField = 0xfd; pField += FIELD_WIDTH_PER_TYPE - 1;
			break;

		case 5:
			// clock
			pField += (SCREEN_HEIGHT - 2) * FIELD_WIDTH_PER_TYPE;
			*(pField++) = 0x00; *pField = 0x03; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x00; *pField = 0x03; pField += FIELD_WIDTH_PER_TYPE - 1;
			pField += FIELD_WIDTH_PER_TYPE;
			*(pField++) = 0x00; *pField = 0x0f; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x80; *pField = 0xd0; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x80; *pField = 0xd8; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0xb0; *pField = 0x16; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0xb0; *pField = 0x10; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x00; *pField = 0x0f; pField += FIELD_WIDTH_PER_TYPE - 1;
			pField += FIELD_WIDTH_PER_TYPE;
			*(pField++) = 0x00; *pField = 0x0c; pField += FIELD_WIDTH_PER_TYPE - 1;
			*(pField++) = 0x00; *pField = 0x0c; pField += FIELD_WIDTH_PER_TYPE - 1;
			break;

		case 6:
			// diehard
			pField++;
			*pField = 0x02; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0xc0; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x47;
			move = 130;
			break;
		
		case 7:
			// 8
			pField++;
			*pField = 0x00; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x07; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x07; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x07; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x38; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x38; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x38;
			break;
		
		case 8:
			// acorn
			pField++;
			*pField = 0x20; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x08; pField += FIELD_WIDTH_PER_TYPE;
			*pField = 0x67;
			move = 680;
			break;
	}
	
	configuration++;

	searchView(&viewX, &viewY);

	render();
}


void lifeShowField()
{
	int i;
	for (i = 0; i < DISPLAYSIZE; i++)
		disp[i] = viewBuffer[i];
}

void lifeCalcNext()
{
	int cells = render();
	
	move--;

	if (cells < 4)
		searchView(&viewX, &viewY);

	if (move % 8 == 0)
	{
		view_history[move / 8 % 4] = cells;
		if (view_history[0] == cells && view_history[1] == cells &&
			view_history[2] == cells && view_history[3] == cells)
				searchView(&viewX, &viewY); // find a better view
	}

	cells = lifeNext();

	if (move == 0)
	{
		lifeInit(); 
	}

}
