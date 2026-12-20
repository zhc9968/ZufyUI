###block_green_start
**Recommended**

- Include `ZufyUIProfessional.h` and choose only the needed LogViewer, CodeEditor, Hex/JsonViewer, Markdown, ImageViewer, Dock, Ribbon or Diagram.
###block_green_end

###block_red_start
**Error**

- PropertyGrid, VirtualTreeGrid, Timeline, DiffViewer, CommandPalette and CommandBar are outside the official API; FileExplorer is a separately planned extension.
###block_red_end

- `ZufyUIProfessional.h` supplies log, code, terminal, hex, JSON, Markdown, image, docking, Ribbon, diagram and WebView2 host adapters; private composite controls stay out of the main library.