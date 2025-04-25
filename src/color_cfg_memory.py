import json
import re
import sys
from collections import defaultdict
import matplotlib.cm as cm
import matplotlib.colors as colors


def infer_max_usage(jsonl_file: str) -> dict:
    '''
    Parses the given jsonl file to construct a dictionary of basic block max memory usage
    (basic block -> max usage)
    '''
    max_usage = defaultdict(int)
    mem_bb_locations = {} # address -> (function, basic block) - useful in case of reallocs
    cur_mem = defaultdict(int) # to keep track of memory sizes in case of realloc within same block

    with open(jsonl_file, 'r') as f:
        for line in f:
            event = json.loads(line)
            if 'parent_bb' not in event: # ignore lines that are not about allocation
                continue
            
            print(event)
            bb = (event['parent_function'], event['parent_bb'])
            if event['kind'] in ['malloc', 'calloc', 'strdup', 'strndup', 'asprintf']:
                max_usage[bb] += event['size']
                mem_bb_locations[event['address']] = bb
                cur_mem[event['address']] = event['size']
            elif event['kind'] == 'realloc':
                # determine usage - if in same block, subtract old memory amount
                max_usage[bb] += event['size']
                if mem_bb_locations[event['old_address']] == bb:
                    max_usage[bb] -= cur_mem[event['old_address']]

                # update cur_mem and locations
                mem_bb_locations[event['new_address']] = bb
                del cur_mem[event['old_address']] # delete first in case its the same address
                cur_mem[event['new_address']] = event['size']
            elif event['kind'] == 'free':
                del cur_mem[event['address']]
            elif event['kind'] == 'getline':
                max_usage[bb] += event['size']

                mem_bb_locations[event['new_address']] = bb

                if event['old_address'] != "(nil)":  # then this is like a realloc
                    if mem_bb_locations[event['old_address']] == bb:
                        max_usage[bb] -= cur_mem[event['old_address']]

                    del cur_mem[event['old_address']]
                
                # must do this after in case old_adress is the same
                cur_mem[event['new_address']] = event['size']
    
    return max_usage

def get_bb_colors(max_usage: dict) -> dict:
    '''
    Transforms the given max usage dictionary into a dictionary of colors for each
    basic block (basic block -> hex color)
    '''
    # initialize return val
    bb_colors = {}

    # normalize memory usage
    if max_usage:
        all_usage = list(max_usage.values())
        minval = min(all_usage)
        maxval = max(all_usage)
        norm = colors.Normalize(vmin=minval, vmax=maxval)
        cmap = cm.get_cmap('coolwarm')

        # map colors to bb
        for bb, usage in max_usage.items():
            hex_color = cmap(norm(usage))
            bb_colors[bb] = colors.to_hex(hex_color)
    
    return bb_colors

def color_dot_file(bb_colors: dict, input_dot_file: str, output_dot_file: str) -> None:
    '''
    Given a dictionary of basic block colors (basic block -> hex color), alters the
    content of the input dot file to add coloring and outputs a new dot file
    '''
    # parse dot file to color nodes
    with open(input_dot_file, 'r') as f:
        dot_lines = f.readlines()

    # get the function name from the first line of the dot file
    fn_name = ""
    match = re.search(r"'(.*?)'", dot_lines[0])
    if match:
        fn_name = match.group(1)
    else:
        raise RuntimeError(f"Error: unable to extact function name from dot file: {input_dot_file}")


    colored_cfg_lines = []
    node_pattern = re.compile(r'(Node\w+) \[shape=record,label="\{([^:]+):')

    # modify given dot file to add color for the nodes
    for line in dot_lines:
        match = node_pattern.search(line)

        if match:
            node_name, bb_name = match.groups()
            # node is colored gray if no memory allocations
            color = bb_colors.get((fn_name, bb_name), "#d3d3d3")
            line = line.replace('[shape=record,', f'[shape=record, style=filled, fillcolor="{color}",')

        colored_cfg_lines.append(line)

    # save output dot file
    output_dot_file = re.sub(r'^(.*?)(\.\w+\.colored_cfg_memory\.dot)$', r'\1.mem_time\2', output_dot_file)
    with open(output_dot_file, 'w') as f:
        f.writelines(colored_cfg_lines)


if __name__ == "__main__":
    if len(sys.argv) != 4:
        print("Warning: should be [python3 color_cfg_memory.py <jsonl_file> <input_dot_file> <output_dot_file>]")
        sys.exit(1)
    jsonl_file = sys.argv[1]
    input_dot_file = sys.argv[2]
    output_dot_file = sys.argv[3]

    max_usage = infer_max_usage(jsonl_file)
    bb_colors = get_bb_colors(max_usage)
    color_dot_file(bb_colors, input_dot_file, output_dot_file)