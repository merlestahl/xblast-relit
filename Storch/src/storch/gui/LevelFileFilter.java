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
 
package storch.gui;

import java.io.File;
import swingwtx.swing.*;
import swingwtx.swing.filechooser.*;

/**
 *  This class is used to filter out the level files in the swing <code>FileChooser</code>.
 *
 *  @author     Tobias Johansson
 */
public class LevelFileFilter extends FileFilter {

    /**
     *  Checks if a specified <code>File</code> object will pass this filter.
     *
     *  @param  f  The file to check
     *  @return    true if the file will pass the filter, false otherwise.
     */
    public boolean accept(File f) {
        if(f.isDirectory()) {
            return true;
        }

        String extension = getExtension(f);
        if(extension != null) {
            if(extension.equals("h") || extension.equals("xal")) {
                return true;
            } else {
                return false;
            }
        }

        return false;
    }


    /**
     *  Returns a description of this filter that will be shown in the <code>FileChooser</code>.
     *
     *  @return    A <code>String</code> description of this filter.
     */
    public String getDescription() {
        return "XBlast levels (*.h, *.xal)";
    }


    /**
     *  Extract the file extension of a <code>File</code>.
     *
     *  @param  f  The <code>File</code> to be examined
     *  @return    The file extension (without the dot)
     */
    public static String getExtension(File f) {
        String ext = null;
        String s = f.getName();
        int i = s.lastIndexOf('.');

        if(i > 0 && i < s.length() - 1) {
            ext = s.substring(i + 1).toLowerCase();
        }
        return ext;
    }

}

