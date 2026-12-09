class DynamicLight
  def initialize(viewport)
  	<% if DEBUG %>
    @debug_sprite = Sprite.new(viewport)
    @debug_sprite.bitmap = Bitmap.new(1, 1)
    @debug_sprite.bitmap.fill_rect(0,0,1,1,Color.new(255,255,255))
    @debug_sprite.scale_x = Graphics.width
    @debug_sprite.scale_y = Graphics.height
    @debug_sprite.visible = false
    @debug_sprite.order = -1
	<% end %>

    @light_sprite = LightMap.new(viewport)
    @light_sprite.wallmap = Bitmap.new($game_map.width * 32, $game_map.height * 32)
    @light_sprite.wallmap.fill_rect(Rect.new(0, 0, @light_sprite.wallmap.width, @light_sprite.wallmap.height), Color.new(255, 128, 0))
    
    if File.exist?("Graphics/Tilesets/Wallmaps/#{$game_map.tileset_name}.png")
      wallmap = RPG::Cache::tileset("Wallmaps/#{$game_map.tileset_name}")
      for x in 0...$game_map.width
        for y in 0...$game_map.height
          draw_tile(x, y, 0, wallmap, @light_sprite.wallmap)
          draw_tile(x, y, 1, wallmap, @light_sprite.wallmap)
          draw_tile(x, y, 2, wallmap, @light_sprite.wallmap)
        end
      end
    end

    <% if DEBUG %>
    @update_connection = Graphics.viewport_resized do |w, h|
      @debug_sprite.scale_x = w
      @debug_sprite.scale_y = h
    end
    <% end %>
    
    if $light == nil
      return
    end

    $light.static_lights.each do |source|
      @light_sprite.add_static_source(
        source[0],
        source[1],
        source[2],
        source[3],
        source[4]
      )
    end
    @light_sprite.ambient = $light.ambient_light
  end

  def dispose
  	<% if DEBUG %>
    @update_connection.disconnect
    <% end %>
    @light_sprite.wallmap.dispose
    @light_sprite.dispose
    <% if DEBUG %>
    @debug_sprite.bitmap.dispose
    @debug_sprite.dispose
    <% end %>
  end

  def update
    # dont render light if its disabled or not awaked
    @light_sprite.visible = Settings[:light] && $light.awaked
    <% if DEBUG %>
    @debug_sprite.visible = Settings[:debug_lightmap] && @light_sprite.visible
    <% end %>
    if !@light_sprite.visible
      return
    end

    @light_sprite.scale = 2 ** Settings[:light_scale]
    @light_sprite.smooth = Settings[:light_smooth]
    @light_sprite.snap_to_map = Settings[:light_snap]
    @light_sprite.camera_x = $game_map.display_x.to_i / 4
    @light_sprite.camera_y = $game_map.display_y.to_i / 4
    @light_sprite.tilemap_offset_x = ($game_map.display_x.to_i / 128) * 32 - $game_map.display_x.to_i / 4
    @light_sprite.tilemap_offset_y = ($game_map.display_y.to_i / 128) * 32 - $game_map.display_y.to_i / 4

    if $light.update_clear_lights
      @light_sprite.clear_static_sources()
      @light_sprite.clear_dynamic_sources()
      $light.update_clear_lights = false
    end
    if $light.update_ambient_light
      @light_sprite.ambient = $light.ambient_light
      $light.update_ambient_light = false
    end
    if $light.update_remove_static_light.length > 0
      $light.update_remove_static_light.each do |source|
        @light_sprite.remove_static_source(source[0], source[1])
      end
      $light.update_remove_static_light = []
    end
    if $light.update_static_lights.length > 0
      $light.update_static_lights.each do |source|
        @light_sprite.add_static_source(
          source[0] + 0.5,
          source[1] + 0.5,
          source[2],
          source[3],
          source[4]
        )
      end
      $light.update_static_lights = []
    end

    # clear all npc light
    @light_sprite.clear_dynamic_sources()
    
    # player light
    table_offset = ($game_player.direction - 2) * 2
    offset_x = $light.plr_light_table[table_offset]
    offset_y = $light.plr_light_table[table_offset + 1]
    power_mult = $light.plr_light_table[table_offset + 2]
    plr_light = [
      $game_player.real_x / 128.0 + offset_x,
      $game_player.real_y / 128.0 + offset_y,
      $game_player.screen_z + 128,
      $light.plr_light_power * power_mult,
      $light.plr_light_radius_lerped,
      $light.plr_light_color
    ]
    
    if has_effect(plr_light, $game_player.real_y)
      @light_sprite.add_dynamic_source(plr_light[0], plr_light[1], plr_light[3], plr_light[4], plr_light[5])
    end

    # add npc light
    $light.dynamic_lights.each { |npc_light_source|
      npc_light = [$game_map.events[npc_light_source[0]].real_x / 128.0, $game_map.events[npc_light_source[0]].real_y / 128.0, $game_map.events[npc_light_source[0]].screen_z + 128, npc_light_source[1], npc_light_source[2], npc_light_source[3]]
      if has_effect(npc_light, $game_map.events[npc_light_source[0]].real_y)
        @light_sprite.add_dynamic_source(npc_light[0], npc_light[1] - 0.5, npc_light[3], npc_light[4], npc_light[5])
      end
    }
  end
  
  def tile_to_atlas(tile_id)
    tile_id -= 384 # bcz autotiles
    y = tile_id / 8
    x = tile_id - y * 8
    [x * 32, y * 32]
  end

  def has_effect(source, char_y = 0)
    source[3] != 0 && source[4] > 0 && source[5].alpha >= 0 && (source[5].red != 0 || source[5].green != 0 || source[5].blue != 0)
  end

  def draw_tile(x, y, z, src, dest)
    id = $game_map.data[x, y, z]
    if id >= 384
      tx, ty = tile_to_atlas(id)
      dest.stretch_blt(Rect.new(x * 32, y * 32, 32, 32), src, Rect.new(tx, ty, 32, 32))
    #elsif id >= 48
    #  autotile_name = $game_map.autotile_names[id / 48 - 1]
    #  if autotile_name != "" && File.exist?("Graphics/Autotiles/Wallmaps/#{autotile_name}.png")
    #    autotile_bitmap = RPG::Cache.autotile("Wallmaps/#{autotile_name}")
    #    draw_autotile(x, y, id, dest, autotile_bitmap)
    #  end
    end
  end

  def draw_autotile(x, y, id, dest, src)
    id -= id / 48 * 48

    dest.stretch_blt(Rect.new(x * 32,      y * 32,      16, 16), src, RECTS[id * 4])
    dest.stretch_blt(Rect.new(x * 32 + 16, y * 32,      16, 16), src, RECTS[id * 4 + 1])
    dest.stretch_blt(Rect.new(x * 32,      y * 32 + 16, 16, 16), src, RECTS[id * 4 + 2])
    dest.stretch_blt(Rect.new(x * 32 + 16, y * 32 + 16, 16, 16), src, RECTS[id * 4 + 3])
  end

  RECTS = [
  # 0
    Rect.new( 32,  64, 16, 16 ), # ####
    Rect.new( 48,  64, 16, 16 ), # #CC#
    Rect.new( 32,  80, 16, 16 ), # #CC#
    Rect.new( 48,  80, 16, 16 ), # ####
  # 1
    Rect.new( 64,   0, 16, 16 ), # -###
    Rect.new( 48,  64, 16, 16 ), # #CC#
    Rect.new( 32,  80, 16, 16 ), # #CC#
    Rect.new( 48,  80, 16, 16 ), # ####
  # 2
    Rect.new( 32,  64, 16, 16 ), # ###-
    Rect.new( 80,   0, 16, 16 ), # #CC#
    Rect.new( 32,  80, 16, 16 ), # #CC#
    Rect.new( 48,  80, 16, 16 ), # ####
  # 3
    Rect.new( 64,   0, 16, 16 ), # -##-
    Rect.new( 80,   0, 16, 16 ), # #CC#
    Rect.new( 32,  80, 16, 16 ), # #CC#
    Rect.new( 48,  80, 16, 16 ), # ####
  # 4
    Rect.new( 32,  64, 16, 16 ), # ####
    Rect.new( 48,  64, 16, 16 ), # #CC#
    Rect.new( 32,  80, 16, 16 ), # #CC#
    Rect.new( 80,  16, 16, 16 ), # ###-
  # 5
    Rect.new( 64,   0, 16, 16 ), # -###
    Rect.new( 48,  64, 16, 16 ), # #CC#
    Rect.new( 32,  80, 16, 16 ), # #CC#
    Rect.new( 80,  16, 16, 16 ), # ###-
  # 6
    Rect.new( 32,  64, 16, 16 ), # ###-
    Rect.new( 80,   0, 16, 16 ), # #CC#
    Rect.new( 32,  80, 16, 16 ), # #CC#
    Rect.new( 80,  16, 16, 16 ), # ###-
  # 7
    Rect.new( 64,   0, 16, 16 ), # -##-
    Rect.new( 80,   0, 16, 16 ), # #CC#
    Rect.new( 32,  80, 16, 16 ), # #CC#
    Rect.new( 80,  16, 16, 16 ), # ###-
  # 8
    Rect.new( 32,  64, 16, 16 ), # ####
    Rect.new( 48,  64, 16, 16 ), # #CC#
    Rect.new( 64,  16, 16, 16 ), # #CC#
    Rect.new( 48,  80, 16, 16 ), # -###
  # 9
    Rect.new( 64,   0, 16, 16 ), # -###
    Rect.new( 48,  64, 16, 16 ), # #CC#
    Rect.new( 64,  16, 16, 16 ), # #CС#
    Rect.new( 48,  80, 16, 16 ), # -###
  # 10
    Rect.new( 32,  64, 16, 16 ), # ###-
    Rect.new( 80,   0, 16, 16 ), # #CC#
    Rect.new( 64,  16, 16, 16 ), # #CC#
    Rect.new( 48,  80, 16, 16 ), # -###
  # 11
    Rect.new( 64,   0, 16, 16 ), # -##-
    Rect.new( 80,   0, 16, 16 ), # #CC#
    Rect.new( 64,  16, 16, 16 ), # #CC#
    Rect.new( 48,  80, 16, 16 ), # -###
  # 12
    Rect.new( 32,  64, 16, 16 ), # ####
    Rect.new( 48,  64, 16, 16 ), # #CC#
    Rect.new( 64,  16, 16, 16 ), # #CC#
    Rect.new( 80,  16, 16, 16 ), # -##-
  # 13
    Rect.new( 64,   0, 16, 16 ), # -###
    Rect.new( 48,  64, 16, 16 ), # #CC#
    Rect.new( 64,  16, 16, 16 ), # #CC#
    Rect.new( 80,  16, 16, 16 ), # -##-
  # 14
    Rect.new( 32,  64, 16, 16 ), # ###-
    Rect.new( 80,   0, 16, 16 ), # #CC#
    Rect.new( 64,  16, 16, 16 ), # #CC#
    Rect.new( 80,  16, 16, 16 ), # -##-
  # 15
    Rect.new( 64,   0, 16, 16 ), # -##-
    Rect.new( 80,   0, 16, 16 ), # #CC#
    Rect.new( 64,  16, 16, 16 ), # #CC#
    Rect.new( 80,  16, 16, 16 ), # -##-
  # 16
    Rect.new(  0,  64, 16, 16 ), # -###
    Rect.new( 16,  64, 16, 16 ), # -C#C
    Rect.new(  0,  80, 16, 16 ), # -C#C
    Rect.new( 16,  80, 16, 16 ), # -###
  # 17
    Rect.new(  0,  64, 16, 16 ), # -##-
    Rect.new( 80,   0, 16, 16 ), # -CC#
    Rect.new(  0,  80, 16, 16 ), # -C#C
    Rect.new( 16,  80, 16, 16 ), # -###
  # 18
    Rect.new(  0,  64, 16, 16 ), # -###
    Rect.new( 16,  64, 16, 16 ), # -C#C
    Rect.new(  0,  80, 16, 16 ), # -CC#
    Rect.new( 80,  16, 16, 16 ), # -##-
  # 19
    Rect.new(  0,  64, 16, 16 ), # -##-
    Rect.new( 80,   0, 16, 16 ), # -CC#
    Rect.new(  0,  80, 16, 16 ), # -CC#
    Rect.new( 80,  16, 16, 16 ), # -##-
  # 20
    Rect.new( 32,  32, 16, 16 ), # ----
    Rect.new( 48,  32, 16, 16 ), # #CC#
    Rect.new( 32,  48, 16, 16 ), # ####
    Rect.new( 48,  48, 16, 16 ), # #CC#
  # 21
    Rect.new( 32,  32, 16, 16 ), # ----
    Rect.new( 48,  32, 16, 16 ), # #CC#
    Rect.new( 32,  48, 16, 16 ), # ##C#
    Rect.new( 80,  16, 16, 16 ), # #C#-
  # 22
    Rect.new( 32,  32, 16, 16 ), # ----
    Rect.new( 48,  32, 16, 16 ), # #CC#
    Rect.new( 64,  16, 16, 16 ), # #C##
    Rect.new( 48,  48, 16, 16 ), # -#C#
  # 23
    Rect.new( 32,  32, 16, 16 ), # ----
    Rect.new( 48,  32, 16, 16 ), # #CC#
    Rect.new( 64,  16, 16, 16 ), # #CC#
    Rect.new( 80,  16, 16, 16 ), # -##-
  # 24
    Rect.new( 64,  64, 16, 16 ), # ###-
    Rect.new( 80,  64, 16, 16 ), # C#C-
    Rect.new( 64,  80, 16, 16 ), # C#C-
    Rect.new( 80,  80, 16, 16 ), # ###-
  # 25
    Rect.new( 64,  64, 16, 16 ), # ###-
    Rect.new( 80,  64, 16, 16 ), # C#C-
    Rect.new( 64,  16, 16, 16 ), # #CC-
    Rect.new( 80,  80, 16, 16 ), # -##-
  # 26
    Rect.new( 64,   0, 16, 16 ), # -##-
    Rect.new( 80,  64, 16, 16 ), # #CC-
    Rect.new( 64,  80, 16, 16 ), # C#C-
    Rect.new( 80,  80, 16, 16 ), # ###-
  # 27
    Rect.new( 64,   0, 16, 16 ), # -##-
    Rect.new( 80,  64, 16, 16 ), # #CC-
    Rect.new( 64,  16, 16, 16 ), # #CC-
    Rect.new( 80,  80, 16, 16 ), # -##-
  # 28
    Rect.new( 32,  96, 16, 16 ), # #CC#
    Rect.new( 48,  96, 16, 16 ), # ####
    Rect.new( 32, 112, 16, 16 ), # #CC#
    Rect.new( 48, 112, 16, 16 ), # ----
  # 29
    Rect.new( 64,   0, 16, 16 ), # -#C#
    Rect.new( 48,  96, 16, 16 ), # #C##
    Rect.new( 32, 112, 16, 16 ), # #CC#
    Rect.new( 48, 112, 16, 16 ), # ----
  # 30
    Rect.new( 32,  96, 16, 16 ), # #C#-
    Rect.new( 80,   0, 16, 16 ), # ##C#
    Rect.new( 32, 112, 16, 16 ), # #CC#
    Rect.new( 48, 112, 16, 16 ), # ----
  # 31
    Rect.new( 64,   0, 16, 16 ), # -##-
    Rect.new( 80,   0, 16, 16 ), # #CC#
    Rect.new( 32, 112, 16, 16 ), # #CC#
    Rect.new( 48, 112, 16, 16 ), # ----
  # 32
    Rect.new(  0,  64, 16, 16 ), # -##-
    Rect.new( 80,  64, 16, 16 ), # -CC-
    Rect.new(  0,  80, 16, 16 ), # -CC-
    Rect.new( 80,  80, 16, 16 ), # -##-
  # 33
    Rect.new( 32,  32, 16, 16 ), # ----
    Rect.new( 48,  32, 16, 16 ), # #CC#
    Rect.new( 32, 112, 16, 16 ), # #CC#
    Rect.new( 48, 112, 16, 16 ), # ----
  # 34
    Rect.new(  0,  32, 16, 16 ), # ----
    Rect.new( 16,  32, 16, 16 ), # -C#C
    Rect.new(  0,  48, 16, 16 ), # -###
    Rect.new( 16,  48, 16, 16 ), # -C#C
  # 35
    Rect.new(  0,  32, 16, 16 ), # ----
    Rect.new( 16,  32, 16, 16 ), # -C#C
    Rect.new(  0,  48, 16, 16 ), # -#C#
    Rect.new( 80,  16, 16, 16 ), # -C#-
  # 36
    Rect.new( 64,  32, 16, 16 ), # ----
    Rect.new( 80,  32, 16, 16 ), # C#C-
    Rect.new( 64,  48, 16, 16 ), # ###-
    Rect.new( 80,  48, 16, 16 ), # C#C-
  # 37
    Rect.new( 64,  32, 16, 16 ), # ----
    Rect.new( 80,  32, 16, 16 ), # C#C-
    Rect.new( 64,  16, 16, 16 ), # #C#-
    Rect.new( 80,  48, 16, 16 ), # -#C-
  # 38
    Rect.new( 64,  96, 16, 16 ), # C#C-
    Rect.new( 80,  96, 16, 16 ), # ###-
    Rect.new( 64, 112, 16, 16 ), # C#C-
    Rect.new( 80, 112, 16, 16 ), # ----
  # 39
    Rect.new( 64,   0, 16, 16 ), # -#C-
    Rect.new( 80,  96, 16, 16 ), # #C#-
    Rect.new( 64, 112, 16, 16 ), # C#C-
    Rect.new( 80, 112, 16, 16 ), # ----
  # 40
    Rect.new(  0,  96, 16, 16 ), # -C#C
    Rect.new( 16,  96, 16, 16 ), # -###
    Rect.new(  0, 112, 16, 16 ), # -C#C
    Rect.new( 16, 112, 16, 16 ), # ----
  # 41
    Rect.new(  0,  96, 16, 16 ), # -C#-
    Rect.new( 80,   0, 16, 16 ), # -#C#
    Rect.new(  0, 112, 16, 16 ), # -C#C
    Rect.new( 16, 112, 16, 16 ), # ----
  # 42
    Rect.new(  0,  32, 16, 16 ), # ----
    Rect.new( 80,  32, 16, 16 ), # -CC-
    Rect.new(  0,  48, 16, 16 ), # -##-
    Rect.new( 80,  48, 16, 16 ), # -CC-
  # 43
    Rect.new(  0,  32, 16, 16 ), # ----
    Rect.new( 16,  32, 16, 16 ), # -C#C
    Rect.new(  0, 112, 16, 16 ), # -C#C
    Rect.new( 16, 112, 16, 16 ), # ----
  # 44
    Rect.new(  0,  96, 16, 16 ), # -CC-
    Rect.new( 80,  96, 16, 16 ), # -##-
    Rect.new(  0, 112, 16, 16 ), # -CC-
    Rect.new( 80, 112, 16, 16 ), # ----
  # 45
    Rect.new( 64,  32, 16, 16 ), # ----
    Rect.new( 80,  32, 16, 16 ), # C#C-
    Rect.new( 64, 112, 16, 16 ), # C#C-
    Rect.new( 80, 112, 16, 16 ), # ----
  # 46
    Rect.new(  0,  32, 16, 16 ), # ----
    Rect.new( 80,  32, 16, 16 ), # -CC-
    Rect.new(  0, 112, 16, 16 ), # -CC-
    Rect.new( 80, 112, 16, 16 ), # ----
  # 47
    Rect.new(  0,   0, 16, 16 ), # UUUU
    Rect.new( 16,   0, 16, 16 ), # UCCU
    Rect.new(  0,  16, 16, 16 ), # UCCU
    Rect.new( 16,  16, 16, 16 )  # UUUU
  ]
end
