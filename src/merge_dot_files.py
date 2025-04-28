import sys
import glob
import os
import re

def merge_dot_files(source_name, time_or_mem):
    """
    Merges relevant CFGs for a single C program with proper labeling and color legend.
    """
    suf = "_time" if time_or_mem == "time" else "_mem"

    # collect matching dot files with the same source_name
    dot_files = sorted(glob.glob(f"{source_name}.*.colored_cfg{suf}.dot"))

    # used to see which legend to publish
    # mem_time = False
    mem_use = False

    if not dot_files:
        print(f"Error: no dot files found with {source_name}")
        sys.exit(1)

    merged_lines = [
        f'digraph "CFG for \'{source_name}\' functions" {{\n',
        f'\tlabel="CFG for \'{source_name}\' functions";\n\n'
    ]

    for dot_file in dot_files:
        with open(dot_file, 'r') as f:
            lines = f.readlines()

        # get function name 
        match = re.match(rf"{re.escape(source_name)}\.(.*?)\.colored_cfg{suf}\.dot", os.path.basename(dot_file))
        func_label = match.group(1) if match else "unknown"

        display_label = func_label
        # if 'mem_out' in func_label:
        #     func_label = f"memory_{func_label.replace('mem_out.', '')}"
        #     display_label = f"{func_label.replace('memory_', '')} (memory function calls)"
        #     mem_time = True
        if 'mem_use' in func_label:
            func_label = f"memory_{func_label.replace('mem_use.', '')}"
            display_label = f"{func_label.replace('memory_', '')} (memory usage)"
            mem_use = True

        # for debugging
        # print("function label: ", func_label)
        # print("display label: ", display_label)

        merged_lines.append(f'\n\tsubgraph cluster_{func_label} {{\n')
        merged_lines.append(f'\t\tlabel="Function: {display_label}";\n')

        in_graph = False
        for line in lines:
            if line.strip().startswith("digraph"):
                in_graph = True
                continue
            if in_graph and line.strip() == "}":
                in_graph = False
                continue

            if re.match(r'\s*label="CFG for .* function";', line):
                continue

            # Prefix all node names and their references with the function label
            line = re.sub(r'(?<!\w)(Node\w+)', rf'{func_label}_\1', line)

            if in_graph or (not line.strip().startswith("digraph") and not line.strip() == "}"):
                merged_lines.append(f"\t\t{line}" if line.strip() else line)

        merged_lines.append("\t}\n")

    # add legend at the end of the DOT graph according to what CFGs it has
    # if mem_time:
    #     legend_block = '''
    #     subgraph cluster_legend {
    #         label="Legend";
    #         color=black;
    #         fontsize=12;
    #         legend [shape=none, margin=0, label=<
    #             <TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">
    #                 <TR><TD BGCOLOR="#d3d3d3">not executed</TD></TR>
    #                 <TR><TD BGCOLOR="#b40426">longer execution time </TD></TR>
    #                 <TR><TD BGCOLOR="#da2d29"></TD></TR>
    #                 <TR><TD BGCOLOR="#e74834"></TD></TR>
    #                 <TR><TD BGCOLOR="#ef6240"></TD></TR>              
    #                 <TR><TD BGCOLOR="#a3bee9"></TD></TR>
    #                 <TR><TD BGCOLOR="#7fa2e1"></TD></TR>
    #                 <TR><TD BGCOLOR="#577dd3"></TD></TR>
    #                 <TR><TD BGCOLOR="#3b4cc0">shorter execution time </TD></TR>
    #                 <TR><TD BGCOLOR="#FFC0CB">malloc executed</TD></TR>
    #                 <TR><TD BGCOLOR="#DDA0DD">free executed</TD></TR>
    #                 <TR><TD BGCOLOR="#FFD700">calloc executed</TD></TR>
    #                 <TR><TD BGCOLOR="#32CD32">realloc executed</TD></TR>
    #                 <TR><TD BGCOLOR="#FFA500">strdup executed</TD></TR>
    #                 <TR><TD BGCOLOR="#FF8C69">strndup executed</TD></TR>
    #                 <TR><TD BGCOLOR="#26a69a">asprintf executed</TD></TR>
    #                 <TR><TD BGCOLOR="#9457eb">getline executed</TD></TR>                                                             
    #             </TABLE>
    #         >];
    #     }
    #     '''
    if mem_use:
        legend_block = '''
        subgraph cluster_legend {
            label="Legend";
            color=black;
            fontsize=12;
            legend [shape=none, margin=0, label=<
                <TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">
                    <TR><TD BGCOLOR="#d3d3d3">not executed</TD></TR>
                    <TR><TD BGCOLOR="#b40426">higher max memory usage </TD></TR>
                    <TR><TD BGCOLOR="#da2d29"></TD></TR>
                    <TR><TD BGCOLOR="#e74834"></TD></TR>
                    <TR><TD BGCOLOR="#ef6240"></TD></TR>              
                    <TR><TD BGCOLOR="#a3bee9"></TD></TR>
                    <TR><TD BGCOLOR="#7fa2e1"></TD></TR>
                    <TR><TD BGCOLOR="#577dd3"></TD></TR>
                    <TR><TD BGCOLOR="#3b4cc0">shorter max memory usage </TD></TR>
                </TABLE>
            >];
        }
        '''
    else:
        legend_block = '''
        subgraph cluster_legend {
            label="Legend";
            color=black;
            fontsize=12;
            legend [shape=none, margin=0, label=<
                <TABLE BORDER="0" CELLBORDER="1" CELLSPACING="0" CELLPADDING="4">
                    <TR><TD BGCOLOR="#d3d3d3">not executed</TD></TR>
                    <TR><TD BGCOLOR="#b40426">longer execution time </TD></TR>
                    <TR><TD BGCOLOR="#da2d29"></TD></TR>
                    <TR><TD BGCOLOR="#e74834"></TD></TR>
                    <TR><TD BGCOLOR="#ef6240"></TD></TR>              
                    <TR><TD BGCOLOR="#a3bee9"></TD></TR>
                    <TR><TD BGCOLOR="#7fa2e1"></TD></TR>
                    <TR><TD BGCOLOR="#577dd3"></TD></TR>
                    <TR><TD BGCOLOR="#3b4cc0">shorter execution time </TD></TR>
                </TABLE>
            >];
        }
        '''
    merged_lines.append(legend_block)
    merged_lines.append("}\n")

    output_file = f"{source_name}.colored_cfg{suf}.dot"
    with open(output_file, 'w') as f:
        f.writelines(merged_lines)

    return output_file

if __name__ == "__main__":
    if len(sys.argv) != 3:
        print("Error: should be [python3 merge_dot_files.py <source_name> <time_or_memory>]")
        sys.exit(1)

    source_name = sys.argv[1]
    time_or_mem = sys.argv[2]
    if time_or_mem not in ['time', 'memory', 'mem']:
        print("Error: Second argument should be either \"time\" or \"memory\"")

    merge_dot_files(source_name, time_or_mem)
