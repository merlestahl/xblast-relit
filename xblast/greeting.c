/*
 * XBlast Relit - greetings on special days
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public Licences as published
 * by the Free Software Foundation; either version 2; or (at your option)
 * any later version
 */
#include "xblast.h"

typedef struct
{
	int month, first, last;
	const char *text;
} Greeting;

static const Greeting greeting[] = {
	{2, 6, 8, "Happy Birthday, Papa!"},
	{9, 6, 8, "Happy Birthday, Mama!"},
	{12, 20, 30, "Frohe Weihnachten, Mama und Papa!"},
	{0, 0, 0, NULL},
};

/*
 * get the greeting for today, NULL on all other days
 */
const char *
GetGreeting (void)
{
	const Greeting *g;
	const time_t now = time (NULL);
	const struct tm *today = localtime (&now);

	for (g = greeting; NULL != g->text; g++) {
		if (NULL != today && today->tm_mon + 1 == g->month && today->tm_mday >= g->first
			&& today->tm_mday <= g->last) {
			return g->text;
		}
	}
	return NULL;
}								/* GetGreeting */
