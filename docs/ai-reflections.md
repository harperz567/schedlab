# AI Reflection Log

## Sprint 2

### Xueyan Zhang

I used Claude as my main AI tool this sprint. I used it to plan and write the skeleton code step by step: the Makefile, the REPL loop, the parser, and the fork/exec code. I also used it to draft the glossary and update the README.

AI helped most by keeping each step small. I compiled and tested every piece before moving on, so I understand each file instead of getting one big block of code. One concrete example is the Makefile. Pasting tabs into my terminal kept breaking, so Claude suggested .RECIPEPREFIX, which I did not know about. It also noticed I first ran my setup check on my Mac instead of the Linux VM.

AI also had limits. Long code blocks pasted over SSH got garbled, and one file came out incomplete, so I had to split it into smaller parts. The parser it gave me only splits on spaces, so ls>out is not detected yet. I also had to double check facts against sources instead of trusting them.

### Patrick Araujo

I used DeepSeek this sprint to understand the skeleton code and to help with the bibliography, but in both cases I drove the work: I picked the topics I wanted sources for, asked it to find candidates, and then opened every link myself to check authors, years, and line numbers, which is how I caught a couple of wrong entries before committing.

AI helped when I asked specific questions, but vague questions got generic answers and it assumed I already knew C, so I had to slow it down, and the same habit applied to the bibliography, where I trusted the structure but verified the facts against the real source instead of taking its word for it.

### Isobella Gordon

I already have Spellcast for another class so I used that probably the most since the biggest issue I run into writing code is spelling errors I can't seem to find. Normally I use other 'assistants' or tools like grammarly but for VirtualBox code and command line I've found this tool to be incredibly useful. Additionally I used Claude for assitance with select parts of the skelleton when I came across issues, and to clean everything up at the end since I tend to be hesitant about changing my code and usually comment out sections rather than deleting them off the bat so the end product can get a little messy.

AI was definitely very helpful and I believe reduced the overall amount of time this assignment took because the ideation and base of a lot of it was straightforward to me but being able to have reliable tools when I hit roadblocks was definitely helpful.

I'm pretty sure in the process of getting rid of comment garbage the AI also removed my actual comments which is unfortunate, but I understand it so I can always add them back.

## Sprint 3

### Xueyan Zhang
This sprint I used Claude again to rewrite the parser, build pipelines, and add a batch mode. I worked in small steps and ran a set of test commands after each one. At the end I merged my teammates' code and ran one test script that covered all five requirements.

The most useful part was understanding pipes. Claude explained that the parent has to close its copy of every pipe end, or the next command never gets EOF and hangs. The test yes | head -3 showed this clearly, since it only returns right away when all the ends are closed. It also suggested putting redirection in its own file, so my teammate and I would not edit the same code.

AI was not perfect. The parser it wrote splits 2> into the word 2 and the symbol >, so redirecting stderr does not work yet. The assignment only needs >, but I only noticed this by reading the code myself. Built-ins inside a pipeline, like cd | wc, also do not work. These are good reminders that I still need to test and read everything.

### Patrick Araujo
For Sprint 3, I took the lead on setting up the IEEE LaTeX template, organizing the paper structure, and getting the PDF to compile in Overleaf. I used AI to help me generate the initial boilerplate for the LaTeX files and to speed up the drafting of the Related Work and Methodology sections.

The AI also struggled with my WSL setup, giving me Git and SSH commands that didn't work because of my VM's network, which I had to troubleshoot and fix on my own. Overall, I drove the whole process of putting the paper together; the AI was just a helpful tool to save time on formatting and LaTeX syntax.

### Isobella Gordon
I used AI this sprint to help me edit some of the sections and pinpoint issues. It was particullarly helpful when it came to navigating ressolving conflicts between files my teammates and I had both editted. Everything I used AI for I made sure to check with tests before moving forward. I also hit a permissions issue at one point that AI helped me to fix because I wasn't sure how to ressolve it otherwise. It also helped me with parts of the README.

AI deffinitely hit some issues specifcally with syntax for some reason, but a lot of these were minor overlooks I was able to fix relatively quickly. Overall I think it sped up the process particularly when working in my Virtual Box because it started getting glitchy at one point.

## Sprint 4 (Cumulative)

### Xueyan Zhang

Looking back over four sprints, my use of Claude changed a lot. In Sprint 1, I used it mostly for planning and drafting, like writing group messages and turning our design into Mermaid sequence diagrams. In Sprint 2, I started using it to write code, but in very small steps. I compiled and tested every step before moving on, and that habit stayed with me for the rest of the project.

In Sprints 3 and 4, I relied on it for harder systems work: the parser, pipelines, and finally the scheduler with SIGCHLD handling. This is where AI helped me understand things, not just type faster. It explained why the parent must close every pipe end, and why our signal handlers are installed without SA_RESTART. Each time, I confirmed the idea with a test, like yes | head -3 returning right away.

AI also made mistakes, and catching them taught me the most. The parser it wrote treats 2> as two tokens, which I found only by reading the code. A Mermaid diagram failed because a participant named Loop clashed with a keyword. Long code blocks pasted over SSH sometimes got garbled, so I learned to paste in parts and check the result. The biggest lessons came from our experiments. I worried that a 20 ms Adaptive target was too loose for a command that takes about 2 ms, so we tested both 5 ms and 20 ms and fixed them before the final run, so we could not just pick the one that looked best. Our data also showed that N could get stuck at 1 after the user stopped typing, which led me to add idle recovery. AI could suggest fixes, but only real data showed the problems.

If I did it again, I would build the benchmark and agree on one test machine much earlier. Our Sprint 3 baseline ran on a different VM, so I had to rerun it on mine. I would also read every generated function before running it, not after.

My main takeaway is that AI makes the first draft cheap, but understanding still comes from testing, reading, and checking. I can explain every line I submitted because I ran and broke each piece myself.

### Patrick Araujo

Looking back, my use of AI went from a search helper to a working partner. In Sprint 1, I used DeepSeek and Claude while we explored topics and wrote the proposal. In Sprint 2, I used DeepSeek to understand the skeleton code and to find candidate sources. I learned quickly that vague questions got generic answers and that suggested sources could be wrong, so I opened every link before committing it. In Sprint 3, AI saved me time on the IEEE LaTeX boilerplate and on first drafts of Related Work and Methodology, but its Git and SSH commands did not work on my WSL setup, and I had to fix that myself.

In Sprint 4, I used Claude much more, partly because of the deadline. It drafted the SJF and Priority policies in `policy.c`. I only trusted the code after building it and running a small batch file where a short job overtook a longer one, which showed me SJF really worked. Claude also drafted our Results and Analysis from the CSV files. The most useful part was not the writing but the checking: it found sentences in our paper that claimed things we never did, like using `runqlat` in our evaluation, and statistical tests showed which of our differences were real and which were noise.

What did not work: AI makes it easy to write text that sounds right. Our professor's Sprint 3 feedback about not forcing citations hit home, because some of our Related Work had been written that way, so in Sprint 4 we removed three sources that did not support anything we built.

If I did it again, I would look harder at whether each related work really affects our proposal, and I would think more about practicality versus efficiency. Our numbers improved, but I am still not sure a user would notice `ls` going from 14 ms to 4 ms, and there is probably a reason shells have not done this before.

My main lesson is that AI can produce the first version of code or text quickly, but understanding comes from testing it, reading it, and questioning it. Where I leaned on AI the most, I understand the system less deeply, and that is the trade-off I would manage better next time.

### Isobella Gordon

Looking back on earlier sprints I notice I used AI a lot less in earlier sprints. I think this was primarily because I was uncomfortable with determining it’s most effective use and was concerned it would destroy my and my teammates code. I started to use it more frequently as I got more comfortable with it and it actually helped me to save a lot of time by the point of sprint 4. I think my initial and continued skepticism was actually a good thing because while it prevented me from fully utilizing it throughout the project- it also kept me on top of the work and making sure I understood each thing it helped me with and that it all made sense. In sprint 2, AI was primarily used for cleaning code, in sprint 3 I mostly used it for combining code conflict help and permissions, and most recently in 4 I also used it for help structuring, organizing and editing code. I also worked with plenty of tools throughout the project including Claude, Spellcast, and ChatGPT.

In sprint 4 AI was pretty useful, one of my tasks in builtins.c involved updating stats to make sure it read the metrics csv and printed a summary, which I spent a good chunk of time considering my approach to based on the overall code structure. AI suggested I keep that part clean and straightforward so it would look inline with the rest of the code and instead build out the actual work in the metrics_stats() function in metrics.c. Which greatly improved readability while also maintaining the structure of our code.

There were a couple times throughout that AI fully disregarded the task at hand so having the awareness to set it back on track in these moments was incredibly important.

If I were to do this assignment again I think I would deffinitely utilize AI more. I have found it to be a very useful tool that significantly cuts down on time when used properly and I deffinitely feel more comfortable using it then I did at the start of this project.

All in all I think AI can deffinitly be useful in cutting down on time as long as it's used properly, not relied on heavily, fully understood, and checked regularly.
