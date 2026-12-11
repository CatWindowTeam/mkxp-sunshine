#!/usr/bin/ruby
require 'zlib'
require 'tempfile'
require 'erb'

def to_boolean(string)
  case string
  when /^(true|t|yes|y|1)$/i then true
  when /^(false|f|no|n|0)$/i then false
  else raise "Cannot convert to boolean: #{string}"
  end
end

def usage
  STDERR.puts "Usage: rpgscript.rb scripts_dir game_dir"
  exit 1
end

usage unless ARGV.length >= 2

scripts_dir = ARGV[0]
game_dir = ARGV[1]
game_data_dir = File.join(game_dir, 'Data')
target_path = nil
debug = false
if ARGV.length == 3
	debug = to_boolean(ARGV[2])
end
DEBUG = debug

unless Dir.exist?(game_data_dir)
  STDERR.puts "error: #{game_dir} does not have a Data subdirectory"
  exit 1
end

Dir.entries(game_data_dir).each do |entry|
  ext = File.extname(entry)
  if ext =~ /\.r[xv]data2?/
    target_path = File.join(game_data_dir, 'xScripts' + ext)
    break
  end
end

unless target_path
  STDERR.puts "warning: could not determine game engine version, assuming XP"
  target_path = File.join(game_data_dir, 'xScripts.rxdata')
end

script_files = Dir.glob(File.join(scripts_dir, '**', '*.rb')).select{ |file| File.file?(file) }

priorities = script_files.map do |file_path|
  priority = 0
  first_line = File.open(file_path, &:gets)

  if first_line &&
     first_line.rstrip.gsub(/[ \t]*(?:$|\r\n?)/, "\n") =~ /#\s*PRIORITY\s+(-?\d+)$/
    priority = $1.to_i
  end

  [priority, file_path]
end

final = priorities.sort_by { |priority, path| [-priority, path] }.map { |priority, path| path }
scripts = []

final.each do |path|
  name = path.delete_suffix('.rb').sub(/^#{Regexp.escape(scripts_dir)}\/?/, '')

  preprocess = Tempfile.create(["#{name}-"])
  preprocess.syswrite(ERB.new(File.read(path)).result(binding))
  Tempfile.create(['', '.mrb']) do |tmp|
    tmp.close

    unless system('mrbc', '-g', '-o', tmp.path, preprocess.path)
      raise "mrbc failed for #{path}"
    end

    bytecode = File.binread(tmp.path)
    scripts << [1, name, Zlib.deflate(bytecode)]
  end
  preprocess.close
end

File.binwrite(target_path, Marshal.dump(scripts))
puts "#{target_path} written."
