from pathlib import Path
def edit(path,a,b):
 p=Path('src')/path;s=p.read_text();assert a in s;p.write_text(s.replace(a,b))
edit('main.cpp','"../../src/gui/style.h"','<gui/style.h>')
edit('main.cpp','"../../../core/src/config.h"','<config.h>')
edit('main.cpp','"../../radio/src/radio_module_interface.h"','<radio_module_interface.h>')
edit('main.cpp','"ch_extravhf_decoder"','"dsd_legacy"')
edit('main.cpp','"oldDSD"','"DSD Legacy"')
edit('dsp/dsd.h','"../../../../core/src/config.h"','<config.h>')
edit('dsp/dsd.h','        int inputBufWritePtr = 0;','')
edit('dsp/dsd.h','int requiredOut = inSymsCtr * 8000 / 48000;', 'int requiredOut = inSymsCtr / 6;')
edit('dsp/dsd.h','inSymsCtr -= requiredOut * 48000 / 8000;', 'inSymsCtr %= 6;')
p=Path('src/dsp/dsd_demod.cpp')
s=p.read_text();a=s.index('        short DSD::getSample()');b=s.index('        int DSD::getSymbol',a)
s=s[:a]+'''        short DSD::getSample() {
            // Refill only when empty. The upstream packer supplies 120 samples.
            if (!inputBufDataRemains) {
                if (finflag < 0) return 0;
                const int count = base_type::_in->read();
                if (count <= 0 || count > DSD_INPUT_BUFF_SIZE) {
                    if (count >= 0) base_type::_in->flush();
                    finflag = -1;
                    return 0;
                }
                std::copy_n(base_type::_in->readBuf, count, inputBuffer);
                base_type::_in->flush();
                inputBufReadPtr = 0;
                inputBufDataRemains = count;
            }
            --inputBufDataRemains;
            ++inSymsCtr;
            return inputBuffer[inputBufReadPtr++];
        }

'''+s[b:];p.write_text(s)
edit('dsp/dsd.h','int status_last_nac = 0;', 'int status_last_nac = 0;\n        int status_alg = -1;')
edit('dsp/dsd.h','bool unmute_encrypted_p25 = true;', 'bool unmute_encrypted_p25 = false;')
edit('dsp/dsd_p25.cpp','if (p25enc == 1) {','status_alg = strtol(algid, NULL, 2);\n      if (p25enc == 1) {')
edit('demodulators/olddsd.h','Last P25 nac: %d', 'Last P25 NAC: 0x%03X')
edit('demodulators/olddsd.h','ImGui::TextColored(p25_color,', '''if (view.status_alg >= 0) ImGui::Text("Last P25 ALGID 0x%02X • %s",view.status_alg,view.status_alg==128?"clear":view.status_alg==0?"unknown":"encryption indicated");
            ImGui::TextColored(p25_color,''')
# Publish a consistent copy for the GUI instead of reading worker-owned strings.
p=Path("src/dsp/dsd.h");s=p.read_text();a=s.index('        bool status_sync = false;',s.index('class DSD :'));b=s.index('    private:',a)
fields=s[a:b];names=[line.split()[1] for line in fields.splitlines() if 'status_' in line]
s=s[:b]+'        struct Status {\n'+fields+'        };\n        Status snapshot(){std::lock_guard<std::mutex> lock(statusMutex);return published;}\n        void publish(){std::lock_guard<std::mutex> lock(statusMutex);published=Status{'+','.join(names)+'};}\n        std::mutex statusMutex;\n        Status published{};\n'+s[b:]
p.write_text(s)
edit('dsp/dsd_demod.cpp','if (finflag < 0) return 0;', 'if (finflag < 0) return 0;\n                publish();')
edit('demodulators/olddsd.h','dsdDec.status_', 'view.status_')
edit('demodulators/olddsd.h','void showMenu() {','void showMenu() {\n            auto view = dsdDec.snapshot();')
