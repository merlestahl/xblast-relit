/*
 * XBlast Relit - greetings on special days
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public Licences as published
 * by the Free Software Foundation; either version 2; or (at your option)
 * any later version
 */
#include "xblast.h"

/* the Christmas days, for the greeting and the levels */
#define CHRISTMAS_FIRST 20
#define CHRISTMAS_LAST  30

typedef struct
{
	int month, first, last;
	const char *text;
} Greeting;

static const Greeting greeting[] = {
	{2, 6, 8, "Happy Birthday, Papa!"},
	{9, 6, 8, "Happy Birthday, Mama!"},
	{12, CHRISTMAS_FIRST, CHRISTMAS_LAST, "Frohe Weihnachten, Mama und Papa!"},
	{0, 0, 0, NULL},
};

/*
 * whether today lies between two days of a month
 */
static XBBool
IsToday (int month, int first, int last)
{
	const time_t now = time (NULL);
	const struct tm *today = localtime (&now);

	return NULL != today && today->tm_mon + 1 == month && today->tm_mday >= first
		&& today->tm_mday <= last;
}								/* IsToday */

/*
 * get the greeting for today, NULL on all other days
 */
const char *
GetGreeting (void)
{
	const Greeting *g;

	for (g = greeting; NULL != g->text; g++) {
		if (IsToday (g->month, g->first, g->last)) {
			return g->text;
		}
	}
	return NULL;
}								/* GetGreeting */

/*
 * whether today is one of the Christmas days
 */
XBBool
IsChristmasTime (void)
{
	return IsToday (12, CHRISTMAS_FIRST, CHRISTMAS_LAST);
}								/* IsChristmasTime */
