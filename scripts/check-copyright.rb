#!/usr/bin/env ruby

require 'find'

SPDX_LINE = "// SPDX-License-Identifier: GPL-3.0-or-later"
COPYRIGHT_LINE = /\/\/ Copyright \(C\) 20[2-9][0-9] .+/

def copyright_present?(file)
  File.open(file, 'r') do |f|
    spdx, copyright = f.each_line.take(2)
    spdx.strip!
    copyright.strip!
    return spdx == SPDX_LINE && COPYRIGHT_LINE.match?(copyright)
  end
rescue
  false
end

def check_directory(dir)
  missing = []
  Find.find(dir) do |path|
    next unless path =~ /\.(c|h)$/
    next unless File.file?(path)
    unless copyright_present?(path)
      missing << path
    end
  end
  missing
end

if ARGV.length == 0
  puts "Usage: #{$0} <directory>"
  exit 1
end

ARGV.each do |path|
  missing_files = check_directory(path)
  unless missing_files.empty?
    puts "Files missing copyright comments:"
    missing_files.each { |f| puts f }
    exit 1
  end
end
