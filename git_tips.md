to pull (grab code from remote, which is the online repo):
- `git pull`

if you have unsaved code, first:
- `git add .` (stands for git add "all", tells git what files *exist*)
- `git stash` (*temporarily* saves it)
- `git pull` (grabs from remote)
- `git stash pop` (grabs from your temporary buffer and merges into what is in remote)
	IF YOU DO NOT NEED YOUR OLD CODE, use: `git stash drop`

to add code to remote:
- `git pull` (ALWAYS pull from remote before you push)
- `git add .`
- `git commit -m "mesage"` (tells git this is important, i am making a "savestate" of sorts. this does need a message, the -m "<message>" is required)
- `git push`
