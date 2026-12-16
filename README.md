# Team Rocket Assembler

This project converts SIC/XE assembly source files into object programs.

## Run the Docker image

You need Docker Desktop. Open Docker Desktop before you start.

1. Open Terminal.
2. Go to the Team-Rocket folder:

<<<<<<< HEAD
g++ -std=c++17 main.cpp opcode_table.cpp -o assembler


For pass 1, use the template.json file and populate accordingly. Create a list for each line
=======
   ```sh
   cd /path/to/Team-Rocket
   ```

3. Run the assembler with the path to your `.txt` file:

   ```sh
   ./run-assembler.sh "/path/to/your-file.txt"
   ```

For example:

```sh
./run-assembler.sh "/Users/your-name/Downloads/code/basics.txt"
./run-assembler.sh "/Users/oluwasojilasaki/Downloads/code/Team-Rocket/functions.txt"
./run-assembler.sh "/Users/oluwasojilasaki/Downloads/code/Team-Rocket/literals.txt"
./run-assembler.sh "/Users/oluwasojilasaki/Downloads/code/Team-Rocket/macros.txt"
99x```


for basics
./run-assembler.sh "/Users/oluwasojilasaki/Downloads/code/Team-Rocket/basic.txt"

You can also run the script without a file path. It will ask you for the path:

```sh
./run-assembler.sh
```

The script builds the Docker image when needed and runs the assembler. It also
sets your host user and group IDs automatically. You do not need to enter them.

The assembler saves its output files in the same folder as your input file:

- `<name>_pass1.json`
- `<name>_intermediate.json`
- `<name>_object_code.txt`

Replace `<name>` with the name of your input file without `.txt`.
>>>>>>> 318437381a7ddab7881a7711112af35bb562846c
