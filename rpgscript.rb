#!/usr/bin/ruby
require 'zlib'
require 'tempfile'

def usage
  STDERR.puts "Tool for building xScripts.rxdata"
  STDERR.puts "\nUsage:"
  STDERR.puts "Create xScripts: rpgscript.rb scripts_dir game_dir"
  exit 1
end

usage unless ARGV.length == 2

scripts_dir = ARGV[0]
game_dir = ARGV[1]

game_data_dir = File.join(game_dir, 'Data')
unless Dir.exist?(game_data_dir)
  STDERR.puts "error: #{game_dir} does not have a Data subdirectory"
  exit 1
end

target_path = nil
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

script_files = Dir.glob(File.join(scripts_dir, '**', '*.rb'))
                   .select { |file| File.file?(file) }

priorities = script_files.map do |file_path|
  priority = 0
  first_line = File.open(file_path, &:gets)

  if first_line &&
     first_line.rstrip.gsub(/[ \t]*(?:$|\r\n?)/, "\n") =~ /#\s*PRIORITY\s+(-?\d+)$/
    priority = $1.to_i
  end

  [priority, file_path]
end

final = priorities.sort_by { |priority, path| [-priority, path] }
                  .map { |priority, path| path }

scripts = []

final.each do |path|
  name = path.delete_suffix('.rb')
             .sub(/^#{Regexp.escape(scripts_dir)}\/?/, '')

  Tempfile.create(['script-', '.mrb']) do |tmp|
    tmp.close

    unless system('mrbc', '-g', '-o', tmp.path, path)
      raise "mrbc failed for #{path}"
    end

    bytecode = File.binread(tmp.path)
    scripts << [1, name, Zlib.deflate(bytecode)]
  end
end

File.binwrite(target_path, Marshal.dump(scripts))
puts "#{target_path} written."
