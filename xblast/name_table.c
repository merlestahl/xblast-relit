/*
 * file name_table.c - every name in the game gets a number, its atom
 *
 * XBlast Relit
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published
 * by the Free Software Foundation; either version 2; or (at your option)
 * any later version
 *
 * This program is distributed in the hope that it will be entertaining,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILTY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General
 * Public License for more details.
 */
#include "xblast.h"

/*
 * atoms count up from 1 in the order in which names are first used
 */
static char **nameOfAtom = NULL;	/* index is the atom */
static int numAtoms = 1;
static int maxAtoms = 0;

static XBAtom *hashTable = NULL;	/* open addressing, 0 is an empty place */
static uint32_t hashSize = 0;

/*
 * find the place of a name, or the empty place where it belongs
 */
static uint32_t
FindPlace (const char *string)
{
	const unsigned char *ptr;
	uint32_t hash = 2166136261u;

	for (ptr = (const unsigned char *)string; 0 != *ptr; ptr++) {
		hash = (hash ^ *ptr) * 16777619u;
	}
	hash &= hashSize - 1;
	while (0 != hashTable[hash] && 0 != strcmp (string, nameOfAtom[hashTable[hash]])) {
		hash = (hash + 1) & (hashSize - 1);
	}
	return hash;
}								/* FindPlace */

/*
 * make room for more names
 */
static void
GrowTables (void)
{
	int i;

	maxAtoms = maxAtoms ? 2 * maxAtoms : 4096;
	nameOfAtom = realloc (nameOfAtom, maxAtoms * sizeof (nameOfAtom[0]));
	assert (NULL != nameOfAtom);
	nameOfAtom[ATOM_INVALID] = NULL;
	/* always keep at least half of the places empty */
	hashSize = 2 * maxAtoms;
	free (hashTable);
	hashTable = calloc (hashSize, sizeof (hashTable[0]));
	assert (NULL != hashTable);
	for (i = 1; i < numAtoms; i++) {
		hashTable[FindPlace (nameOfAtom[i])] = i;
	}
}								/* GrowTables */

/*
 * conversion string to atom
 */
XBAtom
GUI_StringToAtom (const char *string)
{
	uint32_t place;

	assert (NULL != string);
	if (numAtoms >= maxAtoms) {
		GrowTables ();
	}
	place = FindPlace (string);
	if (0 == hashTable[place]) {
		nameOfAtom[numAtoms] = strdup (string);
		assert (NULL != nameOfAtom[numAtoms]);
		hashTable[place] = numAtoms++;
	}
	return hashTable[place];
}								/* GUI_StringToAtom */

/*
 * formatted string to atom
 */
XBAtom
GUI_FormatToAtom (const char *fmt, ...)
{
	char tmp[256];
	va_list argList;

	assert (NULL != fmt);
	va_start (argList, fmt);
	vsnprintf (tmp, sizeof (tmp), fmt, argList);
	va_end (argList);
	return GUI_StringToAtom (tmp);
}								/* GUI_FormatToAtom */

/*
 * convert int to atom
 */
XBAtom
GUI_IntToAtom (int value)
{
	return GUI_FormatToAtom ("%d", value);
}								/* GUI_IntToAtom */

/*
 * conversion atom to string, NULL if there is none
 */
const char *
GUI_AtomToString (XBAtom atom)
{
	return (atom > ATOM_INVALID && atom < numAtoms) ? nameOfAtom[atom] : NULL;
}								/* GUI_AtomToString */

/*
 * convert atom to int or -1
 */
int
GUI_AtomToInt (XBAtom atom)
{
	const char *string = GUI_AtomToString (atom);
	int value;

	if (NULL == string || 1 != sscanf (string, "%d", &value)) {
		return -1;
	}
	return value;
}								/* GUI_AtomToInt */

/*
 * end of file name_table.c
 */
