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
