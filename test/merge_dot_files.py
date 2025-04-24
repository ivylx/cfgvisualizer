import sys
import glob
import os
import re

def merge_dot_files(source_name):
    # collect matching dot files with the same source_name
    dot_files = sorted(glob.glob(f"{source_name}.*.colored_cfg.dot"))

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
        match = re.match(rf"{re.escape(source_name)}\.(.*?)\.colored_cfg\.dot", os.path.basename(dot_file))
        func_label = match.group(1) if match else "unknown"

        merged_lines.append(f'\n\tsubgraph cluster_{func_label} {{\n')
        merged_lines.append(f'\t\tlabel="Function: {func_label}";\n')

        in_graph = False
        for line in lines:
            if line.strip().startswith("digraph"):
                in_graph = True
                continue
            if in_graph and line.strip() == "}":
                in_graph = False
                continue

            # skip inner graph labels
            if re.match(r'\s*label="CFG for .* function";', line):
                continue

            if in_graph or (not line.strip().startswith("digraph") and not line.strip() == "}"):
                merged_lines.append(f"\t\t{line}" if line.strip() else line)

        merged_lines.append("\t}\n")

    merged_lines.append("}\n")

    output_file = f"{source_name}.colored_cfg.dot"
    with open(output_file, 'w') as f:
        f.writelines(merged_lines)

    return output_file

if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("Warning: should be [python3 merge_dot_files.py <source_name>]")
        sys.exit(1)

    source_name = sys.argv[1]
    merge_dot_files(source_name)
