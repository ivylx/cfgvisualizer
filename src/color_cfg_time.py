import json
import re
import sys
from collections import defaultdict
import matplotlib.colors as colors
import matplotlib


def main(jsonl_file, input_dot_file, output_dot_file):
    """
    Parses JSONL file based and edits input .dot file to include coloring based on profiling data.
    Outputs new .dot file with coloring.
    """
    basic_blocks = {}
    profiling_data = defaultdict(list)
    # malloc_blocks = set()
    # free_blocks = set()
    # calloc_blocks = set()
    # realloc_blocks = set()
    # strdup_blocks = set()
    # strndup_blocks = set()
    # asprintf_blocks = set()
    # getline_blocks = set()
    # mem_event = False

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
            # # parse for malloc events
            # elif event['kind'] == 'malloc':
            #     malloc_blocks.add((event['parent_function'], event['parent_bb']))
            #     mem_event = True
            #     # for debugging
            #     # print("malloc added")
            # # parse for free events
            # elif event['kind'] == 'free':
            #     free_blocks.add((event['parent_function'], event['parent_bb']))
            #     mem_event = True
            #     # for debugging
            #     # print("free added")
            # # parse for calloc events
            # elif event['kind'] == 'calloc':
            #     calloc_blocks.add((event['parent_function'], event['parent_bb']))
            #     mem_event = True
            #     # for debugging
            #     # print("calloc added")
            # # parse for realloc events
            # elif event['kind'] == 'realloc':
            #     realloc_blocks.add((event['parent_function'], event['parent_bb']))
            #     mem_event = True
            #     # for debugging
            #     # print("realloc added")
            # # parse for strdup events
            # elif event['kind'] == 'strdup':
            #     strdup_blocks.add((event['parent_function'], event['parent_bb']))
            #     mem_event = True
            #     # for debugging
            #     # print("strdup added")
            # elif event['kind'] == 'strndup':
            #     strdup_blocks.add((event['parent_function'], event['parent_bb']))
            #     mem_event = True
            #     # for debugging
            #     # print("strndup added")
            # # parse for asprintf events
            # elif event['kind'] == 'asprintf':
            #     asprintf_blocks.add((event['parent_function'], event['parent_bb']))
            #     mem_event = True
            #     # for debugging
            #     # print("asprintf added")
            # # parse for getline events
            # elif event['kind'] == 'getline':
            #     getline_blocks.add((event['parent_function'], event['parent_bb']))
            #     mem_event = True
            #     # for debugging
            #     # print("getline added")                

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
        cmap = matplotlib.colormaps['coolwarm']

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
    # memory_colored_cfg_lines = []
    node_pattern = re.compile(r'(Node\w+) \[shape=record,label="\{([^:]+):')

    # modify given dot file to add color for the nodes
    for line in dot_lines:
        # mem_line = ""
        match = node_pattern.search(line)
        if match:
            node_name, bb_name = match.groups()
            # node is colored gray if its not executed
            color = bb_colors.get(bb_name, "#d3d3d3")
            # mem_color = "#d3d3d3"

            # only for memory_usage cfg
            # if mem_event:
            #     for (func, block) in malloc_blocks:
            #         if block == bb_name:
            #             # pink
            #             mem_color = "#FFC0CB"
            #     for (func, block) in free_blocks:
            #         if block == bb_name:
            #             # purple
            #             mem_color = "#DDA0DD" 
            #     for (func, block) in calloc_blocks:
            #         if block == bb_name:
            #             # yellow
            #             mem_color = "#FFD700"
            #     for (func, block) in realloc_blocks:
            #         if block == bb_name:
            #             # green
            #             mem_color = "#32CD32"
            #     for (func, block) in strdup_blocks:
            #         if block == bb_name:
            #             # orange
            #             mem_color = "#FFA500"
            #     for (func, block) in strndup_blocks:
            #         if block == bb_name:
            #             # peach
            #             mem_color = "#FF8C69"
            #     for (func, block) in asprintf_blocks:
            #         if block == bb_name:
            #             # teal
            #             mem_color = "#26a69a"
            #     for (func, block) in getline_blocks:
            #         if block == bb_name:
            #             # lavender indigo
            #             mem_color = "#9457eb"                                                                                         
            #     mem_line = line.replace('[shape=record,', f'[shape=record, style=filled, fillcolor="{mem_color}",')
      

            line = line.replace('[shape=record,', f'[shape=record, style=filled, fillcolor="{color}",')

        colored_cfg_lines.append(line)
        # if mem_event:
        #     memory_colored_cfg_lines.append(mem_line if mem_line else line)

    # save output dot file
    with open(output_dot_file, 'w') as f:
        f.writelines(colored_cfg_lines)
    
    # if mem_event:
    #     output_dot_file = re.sub(r'^(.*?)(\.\w+\.colored_cfg\.dot)$', r'\1.mem_out\2', output_dot_file)
    #     # for debugging
    #     # print("new output file name for malloc/free: ", output_dot_file)
    #     # print("outputted malloc/free cfg")
    #     with open(output_dot_file, 'w') as f:
    #         f.writelines(memory_colored_cfg_lines)

if __name__ == "__main__":
    if len(sys.argv) != 4:
        print("Warning: should be [python3 color_cfg.py <jsonl_file> <input_dot_file> <output_dot_file>]")
        sys.exit(1)
    jsonl_file = sys.argv[1]
    input_dot_file = sys.argv[2]
    output_dot_file = sys.argv[3]
    main(jsonl_file, input_dot_file, output_dot_file)
