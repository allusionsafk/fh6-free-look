// Lays out the real game program in memory as Windows would, without running any of it, and lets the add-on's search loose on it.
#include "../src/freelook.cpp"
int main(int, char **v) {
    FILE *f = fopen(v[1], "rb"); if (!f) return 2; std::vector<char> h(0x1000); fread(h.data(), 1, h.size(), f); auto *nt = (IMAGE_NT_HEADERS *)(h.data() + ((IMAGE_DOS_HEADER *)h.data())->e_lfanew); auto &o = nt->OptionalHeader;
    char *m = (char *)VirtualAlloc((void *)o.ImageBase, o.SizeOfImage, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE); if (!m) { puts("FAIL address taken"); return 2; } memcpy(m, h.data(), h.size()); auto *s = IMAGE_FIRST_SECTION(nt); for (int i = 0; i < nt->FileHeader.NumberOfSections; i++) { fseek(f, s[i].PointerToRawData, SEEK_SET); fread(m + s[i].VirtualAddress, 1, std::min(s[i].SizeOfRawData, s[i].Misc.VirtualSize), f); }
    double t = clock_(); findCode(m); t = clock_() - t; for (auto &c : codes) printf("table at +%llx: %d functions, view %d, position %d, %d more\n", (unsigned long long)((char *)c.table - m), c.n, c.view, c.posD, (int)c.posF.size()); printf("search took %.0f ms\n", t * 1000);
    int xi = 0; auto &d = o.DataDirectory[1]; for (auto *q = (IMAGE_IMPORT_DESCRIPTOR *)(m + d.VirtualAddress); q->Name; q++) if (!_strnicmp(m + q->Name, "xinput", 6)) for (auto *n = (IMAGE_THUNK_DATA *)(m + q->OriginalFirstThunk); n->u1.AddressOfData; n++) if (IMAGE_SNAP_BY_ORDINAL(n->u1.Ordinal) && IMAGE_ORDINAL(n->u1.Ordinal) == 2) xi++;
    printf("controller reads through XInput found: %d\n", xi); puts(codes.size() == 2 && codes[0].n == 119 && codes[1].n == 119 && codes[0].view == 12 && xi == 1 ? "RESULT realexe: all passed" : "RESULT realexe: FAILED"); return 0;
}
