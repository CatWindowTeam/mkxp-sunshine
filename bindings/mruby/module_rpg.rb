def lerp(a, b, t)
  a + (b - a) * t
end

def delta_lerp(a, b, t)
  lerp(a, b, 1.0 - ((1.0 - t) ** Graphics.scaled_delta))
end

class File
  def self.open(path, mode = 'r')
    file = new(path, mode)
    return file unless block_given?

    begin
      yield file
    ensure
      file.close
    end
  end

  def self.readlines(path, _options = nil)
    lines = []
    read(path).each_line { |line| lines << line }
    lines
  end

  def each_line(&block)
    read.each_line(&block)
    self
  end

  def readlines
    lines = []
    each_line { |line| lines << line }
    lines
  end
end

module Kernel
  def save_data(object, filename)
    File.open(filename, 'wb') { |file| Marshal.dump(object, file) }
    nil
  end
end

module Graphics
# 0 - 3:2      - 720x480
# 1 - 4:3      - 640x480 (default)
# 2 - 16:9     - 960x540
# 3 - 16:10    - 960x600
  RESOLUTIONS = [
    {
      :display_name => "4:3 - 640x480",
      :file_tag => "_4_3",
      :width => 640,
      :height => 480,
    },
    {
      :display_name => "3:2 - 720x480",
      :file_tag => "_3_2",
      :width => 720,
      :height => 480,
    },
    {
      :display_name => "16:9 - 960x540",
      :file_tag => "_16_9",
      :width => 960,
      :height => 540,
    },
    {
      :display_name => "16:10 - 960x600",
      :file_tag => "_16_10",
      :width => 960,
      :height => 600,
    },
  ]

  def self.resolutions_names_list
    RESOLUTIONS.map { |res_data| res_data[:display_name] }
  end

  def self.adapted_file(path, extention = ".png")
    return path if File.exist?(path + extention)
  end
end

module Kernel
  def caller
    raise StandardError
  rescue StandardError => e
    e.backtrace || []
  end
  module_function :caller

  def abort(message = nil)
    puts message if message
    raise SystemExit, message || 'exit'
  end
  module_function :abort
end

class SystemExit < Exception
end
