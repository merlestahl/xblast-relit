/*
 * File util.c - file and directory i/o
 *
 * $Id$
 *
 * Program XBLAST
 * (C) by Oliver Vogel (e-mail: m.vogel@ndh.net)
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
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.
 * 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "xblast.h"

/*
 * local variables
 */
static char *userPath;
static char *dataPaths[6];

/* Size of the longest entry in dataPaths. */
static int dataPaths_maxlen;

/* shared buffer for complete filename */
static char zeile[16];

/* no picture is larger than this, neither in width nor in height */
#define MAX_PICTURE 4096

/*
 * set paths for loading and saving
 */
void
InitPaths (const char *datadir)
{
	char *tmp;
	char *home;
	size_t size;
	int i;

	/* set private xblast path */
	home = getenv ("HOME");
	if (NULL == home) {
		userPath = strdup("./user");
		if (!userPath)
			return;
	}
	else {
		size = strlen(home) + 1 + sizeof(XBLAST_USER_DIR);
		userPath = malloc(size);
		if (!userPath)
			return;
		snprintf (userPath, size, "%s/%s", home, XBLAST_USER_DIR);
	}

	size = strlen(userPath) + 20;
	tmp = malloc(size);
	if (!tmp)
		return;

	mkdir (userPath, 0755);
	/* config subdirs */
	snprintf (tmp, size, "%s/config", userPath);
	mkdir (tmp, 0700);
	snprintf (tmp, size, "%s/demo", userPath);
	mkdir (tmp, 0700);
	snprintf (tmp, size, "%s/level", userPath);
	mkdir (tmp, 0700);

	free(tmp);

	i = 0;

	/* the user's own files come first */
	dataPaths[i++] = userPath;

	/* Default path from command line */
	if (datadir) {
	  dataPaths[i] = strdup(datadir);
	  i++;
	}

	/* check environment for xblast search path. */
	dataPaths[i] = getenv ("XBLASTDIR");
	if (dataPaths[i]) i++;

	/* In place data */
	dataPaths[i] = strdup(".");
	if (dataPaths[i]) i++;

	/* system wide data */
	dataPaths[i] = strdup(GAME_DATADIR);
	if (dataPaths[i]) i++;

	/* Compute largest path. */
	dataPaths_maxlen = strlen(userPath);
	for(i=0; dataPaths[i]; i++) {
		if (dataPaths_maxlen < strlen(dataPaths[i]))
			dataPaths_maxlen = strlen(dataPaths[i]);
	}

}								/* InitPaths */

/* Return full path to a file. Path must be free'd by caller. mode is
 * either "r" or "w".  */
char *GetFilePath(const char *path, const char *name, const char *ext, const char *mode)
{
	int i;
	char *fullpath;
	size_t size;

	/* sanity checks */
	assert (path);
	assert (name);
	assert (ext);

	size = dataPaths_maxlen + 1 + strlen(path) + 1 + strlen(name) + 1 + strlen(ext) + 1;
	fullpath = malloc(size);
	if (!fullpath)
		return NULL;

	if (strcmp(path, "config") == 0 || mode[0] == 'w') {
		/* Everything is saved in the user's own folder, the game data
		 * stays as it is. Config files may not be created yet, and thus
		 * their access will always fail. This is hack'ish. */
		snprintf (fullpath, size, "%s/%s/%s.%s", userPath, path, name, ext);
		return fullpath;
	}

	/* Check file access, in directories given in path list   */
	for (i = 0; dataPaths[i]; i++) {
		snprintf (fullpath, size, "%s/%s/%s.%s", dataPaths[i], path, name, ext);
		if (!access(fullpath, R_OK)) {
			return fullpath;
		}
	}

	free(fullpath);

	return NULL;
}

/*
 *   find and open an xblast data file.
 */
FILE *
FileOpen (const char *path, const char *name, const char *ext, const char *mode)
{
	FILE *fp;
	int i;
	char *fullpath;
	XBBool missing = XBFalse;

	/* sanity checks */
	assert (NULL != path);
	assert (NULL != name);
	assert (NULL != ext);
	assert (NULL != mode);

	fullpath = GetFilePath(path, name, ext, mode);
	if (fullpath) {
		fp = fopen (fullpath, mode);
		missing = (NULL == fp && ENOENT == errno);
		free(fullpath);
		
		if (fp) {
			/* file opened succesfully, use fclose to close it */
			return fp;
		}
	}

	/* there are no settings yet when the game is started for the first time */
	if (missing && 'r' == mode[0] && 0 == strcmp (path, "config")) {
		return NULL;
	}

	/* sorry file opening failed */
	fprintf (stderr, "failed to open file \"%s/%s.%s\".\n", path, name, ext);
	for (i = 0; dataPaths[i]; i++) {
		fprintf(stderr,"%i : %s\n",i,dataPaths[i]);
	}
	return NULL;
}								/* FileOpen */

/**********************
 * creating dir lists *
 **********************/

/*
 * add a file to list
 */
static void
AddToFileList (XBDir ** pList, const char *name, size_t len, time_t mtime)
{
	XBDir *ptr;
	XBDir *next;
	XBDir *prev = NULL;
	int cmp;
	char tmp[256];
	assert (pList != NULL);
	assert (name != NULL);
	/* names are used as text of limited length everywhere */
	if (len >= sizeof (tmp)) {
		return;
	}
	prev = NULL;
	CopyString (tmp, len + 1, name);
	for (ptr = *pList; ptr != NULL; ptr = ptr->next) {
		cmp = strcmp (ptr->name, tmp);
		if (cmp == 0) {
			/* element already exists */
			return;
		}
		else if (cmp > 0) {
			break;
		}
		prev = ptr;
	}
	/* create new element */
	ptr = calloc (1, sizeof (XBDir));
	assert (ptr != NULL);
	ptr->name = DupString (tmp);
	ptr->mtime = mtime;
	/* insert element after prev */
	if (prev == NULL) {
		next = *pList;
		*pList = ptr;
	}
	else {
		next = prev->next;
		prev->next = ptr;
	}
	ptr->next = next;
}								/* AddToFileList */

/*
 * create file list for dir and extension, recurse optional
 */
XBDir *
CreateFileList (const char *path, const char *ext, XBBool rec)
{
	int i;
	XBDir *list = NULL;
	XBDir *list1 = NULL;
	XBDir *ptr;
	DIR *dp;
	DIR *dp1;
	struct dirent *dirp;
	size_t lenExt;
	size_t lenName;
	struct stat buf;
	char dirName[1024];
	char dirName1[sizeof (dirName) + 256];
	char fileName[sizeof (dirName) + 256];
	char fileName1[512];
	/* sanity check */
	assert (NULL != path);
	assert (NULL != ext);
	assert ('.' != ext[0]);

	/* search all directories */
	lenExt = strlen (ext);
	for (i = 0; dataPaths[i]; i++) {
		Dbg_File ("trying path %s...\n", dataPaths[i]);
		/* create path to search */
		if (snprintf (dirName, sizeof (dirName), "%s/%s", dataPaths[i], path) >= sizeof (dirName)) {
			continue;
		}
		/* open directory to read */
		/* try to open */
		if (NULL == (dp = opendir (dirName))) {
			continue;
		}
		Dbg_File ("opening dir %s\n", dirName);
		/* read files */
		while (NULL != (dirp = readdir (dp))) {
			/* ignore hidden files */
			if (dirp->d_name[0] == '.') {
				continue;
			}
			/* ignore files with wrong extension */
			lenName = strlen (dirp->d_name);
			if (lenName <= lenExt) {
				continue;
			}
			/* check name for sanity */
			if (0 != strcmp (dirp->d_name + lenName - lenExt, ext)) {
				/* if recursive check if directory */
				if (0 != rec) {
					/* it might be a directory */
					snprintf (dirName1, sizeof (dirName1), "%s/%s", dirName, dirp->d_name);
					if (NULL != (dp1 = opendir (dirName1))) {
						closedir (dp1);
						/* create a list of the dir / subdirs */
						list1 = CreateFileList (dirName1, ext, rec);
						/* list not empty */
						if (list1 != NULL) {
							/* save list in sub list */
							for (ptr = list1; NULL != ptr; ptr = ptr->next) {
								/* list name is filename from the path GAME_DATADIR/level */
								snprintf (fileName1, sizeof (fileName1), "%s/%s", dirp->d_name,
										  ptr->name);
								/* add to main list */
								AddToFileList (&list, fileName1, strlen (fileName1),
											   ptr->mtime);
							}
							DeleteFileList (list1);
							list1 = NULL;
						}
						continue;
					}
				}
				continue;
			}
			/* ignore files without modification time */
			snprintf (fileName, sizeof (fileName), "%s/%s", dirName, dirp->d_name);
			if (0 != stat (fileName, &buf)) {
				continue;
			}
			/* add the file */
			AddToFileList (&list, dirp->d_name, lenName - lenExt - 1, buf.st_mtime);
		}
		/* close directory */
		closedir (dp);
	}
	return list;
}								/* CreateFileList */

/*
 * delete a file list
 */
void
DeleteFileList (XBDir * list)
{
	XBDir *next;
	while (NULL != list) {
		next = list->next;
		/* delete data */
		if (list->name != NULL) {
			free (list->name);
		}
		free (list);
		/* continue */
		list = next;
	}
}								/* DeleteFileList */

/******************
 * loading images *
 ******************/


/*
 * swaps bit order of pbm data to xbm format
 */
static void
PbmSwapBits (unsigned char *pbm, int width, int height)
{
	int nbytes;
	static XBBool convTableInit = XBFalse;
	static unsigned convTable[256];
	if (!convTableInit) {
		unsigned i, j;
		unsigned *ptr;
		for (i = 0, ptr = convTable; i < 256; i++, ptr++) {
			*ptr = 0;
			for (j = 0; j < 8; j++) {
				if (i & (1 << j)) {
					*ptr |= (128 >> j);
				}
			}
		}
		convTableInit = XBTrue;
	}
	for (nbytes = (width * height + 7) / 8; nbytes > 0; nbytes--, pbm++) {
		*pbm = convTable[*pbm];
	}
}								/* PbmSwapBits */

/*
 * public function read pbm file
 * load portable bitmap into memory
 */
unsigned char *
ReadPbmFile (const char *path, const char *filename, int *width, int *height)
{
	FILE *fp = NULL;
	unsigned char *pbm = NULL;
	size_t pbmSize;
	assert (width != NULL);
	assert (height != NULL);
	/* try to open file name */
	if (NULL == (fp = FileOpen (path, filename, "pbm", "rb"))) {
		return NULL;
	}
	/* read header */
	if (3 != fscanf (fp, "%15s%d%d%*d%*c", zeile, width, height)
		|| *width <= 0 || *width > MAX_PICTURE || *height <= 0 || *height > MAX_PICTURE) {
		fprintf (stderr, "Failed to read ppm header\n");
		goto Error;
	}
	/* set size */
	pbmSize = ((*width) * (*height) + 7) / 8;
	/* alloc data */
	if (NULL == (pbm = malloc (pbmSize * sizeof (char)))) {
		goto Error;
	}
	/* read data */
	if (pbmSize != fread (pbm, sizeof (char), pbmSize, fp)) {
		goto Error;
	}
	/* swap bit order */
	PbmSwapBits (pbm, *width, *height);

	/* close file */
	fclose (fp);
	return pbm;
	/* error handling */
  Error:
	if (fp != NULL) {
		fclose (fp);
	}
	if (pbm != NULL) {
		free (pbm);
	}
	return NULL;
}								/* ReadPbmFile */

/*
 * public function read pbm file
 * load portable bitmap into memory
 */
unsigned char *
ReadPpmFile (const char *path, const char *filename, int *width, int *height)
{
	FILE *fp = NULL;
	unsigned char *ppm = NULL;
	size_t nPixel;
	assert (width != NULL);
	assert (height != NULL);
	/* try to open for reading */
	if (NULL == (fp = FileOpen (path, filename, "ppm", "rb"))) {
		goto Error;
	}
	/* read header */
	if (3 != fscanf (fp, "%15s%d%d%*d%*c", zeile, width, height)
		|| *width <= 0 || *width > MAX_PICTURE || *height <= 0 || *height > MAX_PICTURE) {
		fprintf (stderr, "Failed to read ppm header\n");
		goto Error;
	}
	nPixel = 3 * (*width) * (*height);
	/* alloc data */
	if (NULL == (ppm = malloc (nPixel * sizeof (char)))) {
		goto Error;
	}
	/* read data */
	if (nPixel != fread (ppm, sizeof (char), nPixel, fp)) {
		goto Error;
	}
	/* close file */
	fclose (fp);

	/* that's all */
	return ppm;
	/* error handling */
  Error:
	if (fp != NULL) {
		fclose (fp);
	}
	if (ppm != NULL) {
		free (ppm);
	}
	return NULL;
}								/* ReadPpmFile */


/*
 * load  Extended Pixmap (.epm) into memory
 */
unsigned char *
ReadEpmFile (const char *path, const char *filename, int *width, int *height, int *depth)
{
	FILE *fp = NULL;
	unsigned char *epm = NULL;
	unsigned char *buf = NULL;
	size_t nPixel;
	assert (width != NULL);
	assert (height != NULL);
	assert (depth != NULL);
	/* try to open for reading */
	if (NULL == (fp = FileOpen (path, filename, "epm", "rb"))) {
		fprintf (stderr, "failed to open file \"%s/%s.%s\".\n", path, filename, "epm");
		return NULL;
	}
	/* read header */
	if (4 != fscanf (fp, "%15s%d%d%*d%d%*c", zeile, width, height, depth)
		|| *width <= 0 || *width > MAX_PICTURE || *height <= 0 || *height > MAX_PICTURE
		|| *depth <= 0 || *depth > 16) {
		fprintf (stderr, "Failed to read epm header\n");
		goto Error;
	}
	/* calc number of pixels */
	nPixel = (*depth) * (*width) * (*height);
	/* alloc data */
	if (NULL == (epm = malloc (nPixel * sizeof (char)))) {
		goto Error;
	}
	/* check magic */
	if (0 == strcmp (zeile, "PX")) {
		/* uncompressed data */
		/* read data */
		if (nPixel != fread (epm, sizeof (char), nPixel, fp)) {
			goto Error;
		}
	}
	else if (0 == strcmp (zeile, "PZ")) {
		/* compressed data */
		size_t i, j, n_bytes, zero_count;
		/* alloc input buffer */
		if (NULL == (buf = malloc (2 * nPixel * sizeof (char)))) {
			goto Error;
		}
		if (0 == (n_bytes = fread (buf, sizeof (char), 2 * nPixel, fp))) {
			goto Error;
		}
		for (i = 0, j = 0; i < n_bytes; i++) {
			if (buf[i]) {
				if (j >= nPixel) {
					goto Error;
				}
				epm[j] = buf[i];
				j++;
			}
			else {
				zero_count = 0;
				do {
					i++;
					if (i >= n_bytes) {
						goto Error;
					}
					zero_count += buf[i];
				} while (buf[i] == 255);
				if (zero_count > nPixel - j) {
					goto Error;
				}
				memset (epm + j, 0, zero_count);
				j += zero_count;
			}
		}
		/* the rest of the picture is missing */
		if (j < nPixel) {
			goto Error;
		}
		free (buf);
	}
	else {
		/* wrong magic word */
		fprintf (stderr, "Wrong magic word \"%s\".\n", zeile);
		goto Error;
	}

	/* close file */
	fclose (fp);
	return epm;
	/* Error handling */
  Error:
	if (fp != NULL) {
		fclose (fp);
	}
	if (epm != NULL) {
		free (epm);
	}
	if (buf != NULL) {
		free (buf);
	}
	return NULL;
}								/* ReadEpmFile */


/*
 * end of file util.h
 */
