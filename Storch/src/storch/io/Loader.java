/*
 *  This file is part of Storch.
 *
 *  Copyright (C) 2001 Tobias Johansson & Tor Andræ
 *
 *  Storch is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  Storch is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with Storch; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

package storch.io;

/**
 * This interface is to be implemented by all loader classes in Storch.
 *
 * @author   Tor Andræ
 */
public interface Loader {

	/**
	 * Loads a level from file.
	 *
	 * @param loadFile			The <code>File</code> to load.
	 * @return					A <code>Level</code> object containing the loaded data.
	 * @exception LoadException If unable to load the level.
	 */
	public storch.Level load(java.io.File loadFile) throws LoadException;

}
