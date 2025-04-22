import json
import re
import sys
from collections import defaultdict
import matplotlib.cm as cm
import matplotlib.colors as colors

def main(jsonl_file, input_dot_file, output_dot_file):
    basic_blocks = {}
    profiling_data = defaultdict(list)

    # parse jsonl file for timestamps for each basic block
    with open(jsonl_file, 'r') as f:
        for line in f:
            event = json.loads(line)

            # ignore malloc events for now
            if event['kind'] != 'bb_time':
                continue
    
            function = event['parent_function']
            bb_name = event['bb_name']
            key = (function, bb_name)

            if event['begin']:
                basic_blocks.setdefault(key, []).append(event['timestamp'])
            else:
                if key in basic_blocks and basic_blocks[key]:
                    start_time = basic_blocks[key].pop(0)
                    duration = event['timestamp'] - start_time
                    profiling_data[key].append(duration)

    # get average of duratons in case a basic block runs multiple times - not just once
    avg_times = {}
    for (function, bb_name), durations in profiling_data.items():
        avg_times[bb_name] = sum(durations) / len(durations)

    # normalize timings between 0 and 1 to use colormap (blue -> red)
    if avg_times:
        all_times = list(avg_times.values())
        min_time = min(all_times)
        max_time = max(all_times)
        norm = colors.Normalize(vmin=min_time, vmax=max_time)
        heatmap = cm.get_heatmap('coolwarm')  

    # map basic block names to color hex values
    bb_colors = {}
    if avg_times:
        for bb_name, avg_time in avg_times.items():
            hex_color = heatmap(norm(avg_time))
            bb_colors[bb_name] = colors.to_hex(hex_color)

    # parse dot file to color nodes
    with open(input_dot_file, 'r') as f:
        dot_lines = f.readlines()

    colored_cfg_lines = []
    node_pattern = re.compile(r'(Node\w+) \[shape=record,label="\{([^:]+):')

    # modify given dot file to add color for the nodes
    for line in dot_lines:
        match = node_pattern.search(line)
        if match:
            node_name, bb_name = match.groups()
            # nodes that ran will have associated color value
            if bb_name in bb_colors:
                color = bb_colors[bb_name]
            # nodes that were not executed will be colored grey
            else:
                color = "#d3d3d3"
            line = line.replace('[shape=record,', '[shape=record, style=filled, fillcolor="{}", '.format(color))
        colored_cfg_lines.append(line)

    # save output dot file
    with open(output_dot_file, 'w') as f:
        f.writelines(colored_cfg_lines)

if __name__ == "__main__":
    if len(sys.argv) != 4:
        print("Usage: python3 color_cfg.py <jsonl_file> <input_dot_file> <output_dot_file>")
        sys.exit(1)
    jsonl_file = sys.argv[1]
    input_dot_file = sys.argv[2]
    output_dot_file = sys.argv[3]
    main(jsonl_file, input_dot_file, output_dot_file)
