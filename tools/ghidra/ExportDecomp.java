// Exports Ghidra decompiler output for every function: <outdir>/<ADDR8>.c
// Usage (headless): -postScript ExportDecomp.java <outdir>
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import java.io.*;

public class ExportDecomp extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        File out = new File(args.length > 0 ? args[0] : "decomp_out");
        out.mkdirs();
        DecompInterface di = new DecompInterface();
        di.openProgram(currentProgram);
        int n = 0;
        for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
            if (monitor.isCancelled()) break;
            DecompileResults r = di.decompileFunction(f, 60, monitor);
            if (r == null || !r.decompileCompleted()) continue;
            String key = String.format("%08X", f.getEntryPoint().getOffset());
            try (PrintWriter w = new PrintWriter(new File(out, key + ".c"), "UTF-8")) {
                w.print(r.getDecompiledFunction().getC());
            }
            n++;
        }
        println("exported " + n + " functions to " + out);
    }
}
