if XBSNDSRV
soundbinaries =  xbsndsrv
else
soundbinaries =  
endif
bin_PROGRAMS =  ${soundbinaries} xblast

xblast_SOURCES = xblast.c util.c str_util.c intro.c introdat.c map.c sprite.c 	color.c status.c player.c action.c bomb.c event.c image.c 	shrink.c func.c info.c ini_file.c atom.c scramble.c 	demo.c debug.c level.c random.c 	game_local.c game_demo.c game_server.c game_client.c game.c	menu.c menu_player.c menu_level.c menu_control.c menu_game.c	menu_network.c menu_extras.c	mi_tool.c mi_base.c mi_button.c mi_color.c mi_combo.c mi_cyclic.c	mi_host.c mi_int.c mi_keysym.c mi_label.c mi_player.c mi_string.c 	mi_tag.c mi_toggle.c mi_map.c mi_stat.c	client.c server.c network.c com.c browse.c	com_to_server.c com_listen.c com_to_client.c com_stream.c 	com_dg_client.c com_dg_server.c com_dgram.c 	com_query.c com_browse.c com_reply.c com_base.c 	net_socket.c net_tele.c net_dgram.c 	central.c com_newgame.c com_to_central.c com_from_central.c com_central.c user.c dat_rating.c 	cfg_main.c cfg_level.c cfg_player.c cfg_game.c cfg_control.c 	cfg_stat.c cfg_demo.c cfg_xblast.c	x11_common.c x11_event.c x11_atom.c x11_config.c x11_msgbox.c	x11c_init.c x11c_image.c x11c_text.c x11c_tile.c x11c_sprite.c 	x11c_pixmap.c x11_sound.c x11_socket.c x11_joystick.c  bot.c

EXTRA_DIST = *.h xblast.man autogen.sh Makefile.w32 Makefile.windows *.ico *.coff xblast.rc 
LDADD =

xbsndsrv_SOURCES = xbsndsrv.c 


game_datadir=@game_datadir@

install-data-local:
	@$(NORMAL_INSTALL)
	if test -d $(srcdir)/image; then \
	  $(mkinstalldirs)     $(game_datadir); \
	  $(mkinstalldirs) $(game_datadir)/image; \
	  cp -r $(srcdir)/image/* $(game_datadir)/image;\
	fi; \
	if test -d $(srcdir)/level; then \
	  $(mkinstalldirs) $(game_datadir)/ ; \
	  $(mkinstalldirs) $(game_datadir)//level; \
	  cp -r $(srcdir)/level/* $(game_datadir)//level;\
	fi \