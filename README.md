# Glinty
This repo is for our CS 450 final project.

## Building

As this is based on a completed version of HW3, it has the same build system. You can set it up with the following:

```bash
mkdir build
cd build
cmake ..
```

On Linux and macOS, you may then run ``make`` in the build directory to compile the program.
On Windows, you may open the Visual Studio solution file and compile it there.

## Running

You can then run it as you would normally. We recomend using the torus2.ply model as it is the best case model 
and what we originally proposed. Though if you are curious it does work on all the models.

```bash
build/learnply2 models/<your model>.ply
```

# In app instructions
The app automatically opens to the Glinty shader,
- You can spin the model like normal with the mouse by clicking the model,and moving your mouse.
- You can increase the density of glints by pressing 'M'
- You can lower the density of glints by pressing 'N'