import json
import re
import sys
from collections import defaultdict
import matplotlib.cm as cm
import matplotlib.colors as colors

def main(jsonl_file, input_dot_file, output_dot_file):
    basic_blocks = {}
    profiling_data = defaultdict(list)
    malloc_blocks = set()
    free_blocks = set()
    malloc_event = False
    free_event = False

    with open(jsonl_file, 'r') as f:
        for line in f:
            event = json.loads(line)

            # parse jsonl file for timestamps for each basic block
            if event['kind'] == 'bb_time':
    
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
            # parse for malloc events
            elif event['kind'] == 'malloc':
                malloc_blocks.add((event['parent_function'], event['parent_bb']))
                malloc_event = True
                print("added")
            # parse for free events
            elif event['kind'] == 'free':
                free_blocks.add((event['parent_function'], event['parent_bb']))
                free_event = True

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
        cmap = cm.get_cmap('coolwarm')  

    # map basic block names to color hex values
    bb_colors = {}
    if avg_times:
        for bb_name, avg_time in avg_times.items():
            hex_color = cmap(norm(avg_time))
            bb_colors[bb_name] = colors.to_hex(hex_color)

    # parse dot file to color nodes
    with open(input_dot_file, 'r') as f:
        dot_lines = f.readlines()

    colored_cfg_lines = []
    memory_colored_cfg_lines = []
    node_pattern = re.compile(r'(Node\w+) \[shape=record,label="\{([^:]+):')

    # modify given dot file to add color for the nodes
    for line in dot_lines:
        mem_line = ""
        match = node_pattern.search(line)
        if match:
            node_name, bb_name = match.groups()
            # node is colored gray if its not executed
            color = bb_colors.get(bb_name, "#d3d3d3")
            mem_color = "#d3d3d3"

            # create labels for malloc and frees at the node its executed
            # label_malloc = ""
            # label_free = ""
            # for (func, block) in malloc_blocks:
            #     if block == bb_name:
            #         label_malloc += "\\nmalloc()"
            # for (func, block) in free_blocks:
            #     if block == bb_name:
            #         label_free += "\\nfree()"

            # only for memory_usage cfg
            if malloc_event or free_event:
                for (func, block) in malloc_blocks:
                    if block == bb_name:
                        mem_color = "#FFC0CB"
                for (func, block) in free_blocks:
                    if block == bb_name:
                        mem_color = "#DDA0DD"     
                mem_line = line.replace('[shape=record,', f'[shape=record, style=filled, fillcolor="{mem_color}",')
      

            line = line.replace('[shape=record,', f'[shape=record, style=filled, fillcolor="{color}",')
            # # insert malloc and free label before end of label block
            # if label_malloc:
            #     line = line.replace('|{<s0>T|<s1>F}}', '  malloc() executed in this block\\l|{<s0>T|<s1>F}}')
            #     memory_colored_cfg_lines.append(line)
            # if label_free:
            #     line = line.replace('|{<s0>T|<s1>F}}', '  free() executed in this block\\l|{<s0>T|<s1>F}}')
                # memory_colored_cfg_lines.append(line)

        colored_cfg_lines.append(line)
        if malloc_event:
            memory_colored_cfg_lines.append(mem_line if mem_line else line)

    # save output dot file
    with open(output_dot_file, 'w') as f:
        f.writelines(colored_cfg_lines)
    
    if malloc_event or free_event:
        output_dot_file = re.sub(r'^(.*?)(\.\w+\.colored_cfg\.dot)$', r'\1.mem_out\2', output_dot_file)
        print(output_dot_file)
        print("outputted malloc/free cfg")
        with open(output_dot_file, 'w') as f:
            f.writelines(memory_colored_cfg_lines)

if __name__ == "__main__":
    if len(sys.argv) != 4:
        print("Warning: should be [python3 color_cfg.py <jsonl_file> <input_dot_file> <output_dot_file>]")
        sys.exit(1)
    jsonl_file = sys.argv[1]
    input_dot_file = sys.argv[2]
    output_dot_file = sys.argv[3]
    main(jsonl_file, input_dot_file, output_dot_file)
