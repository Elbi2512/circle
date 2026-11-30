/* Reuse the real-ROM, matrix keyboard, rendering and disk-sector fixture. */
#define TUBE_BASIC_SNAPSHOT_PATH "tests/build/tube-save-load.ppm"
#define TUBE_BASIC_HARNESS_ONLY
#include "test_tube_basic.c"

static uint8_t saved_program[4096];
static unsigned program_address,program_size;
static const char *image_path="tests/build/tube-save-load.ssd";
static void clear_output(void) { outlen=0; output[0]=0; }
static bool contains_bytes(const uint8_t *p,unsigned n,const char *s) {
    unsigned m=(unsigned)strlen(s);
    for(unsigned i=0;i+m<=n;i++) if(!memcmp(p+i,s,m)) return true;
    return false;
}
static void capture_program(void) {
    /* Find a valid ten-line BASIC program, without assuming PAGE's address. */
    for(unsigned start=0x400;start<0x7000;start++) {
        unsigned at=start,number=10;
        while(number<=100 && at+4<0x8000 && parasite.ram[at]==13 &&
              parasite.ram[at+1]==0 && parasite.ram[at+2]==number &&
              parasite.ram[at+3]>=4 && at+parasite.ram[at+3]<0x8000) {
            at+=parasite.ram[at+3];number+=10;
        }
        if(number==110 && parasite.ram[at]==13 && parasite.ram[at+1]==255 &&
           contains_bytes(parasite.ram+start,at+2-start,"RESTORED PROGRAM OK")) {
            program_address=start;program_size=at+2-start;
            assert(program_size>256 && program_size<sizeof(saved_program));
            memcpy(saved_program,parasite.ram+start,program_size);
            printf("Original tokenized BASIC program: PAGE=%04X length=%u (crosses sector boundary)\n",start,program_size);
            return;
        }
    }
    fputs("Could not locate the entered BASIC program\n",stderr);abort();
}
static void verify_saved_program(void) {
    uint8_t cat[512],payload[4096];
    rewind(disk);assert(fread(cat,1,512,disk)==512);
    assert(cat[0x105]==8); /* exactly one file */
    assert(!memcmp(cat+8,"TUBEPRO",7));assert((cat[15]&0x7f)=='$');
    unsigned size=cat[0x10c]+256u*cat[0x10d]+((cat[0x10e]&0x30)<<12);
    unsigned start=cat[0x10f]+((cat[0x10e]&3)<<8);
    unsigned load_addr=cat[0x108]+256u*cat[0x109]+((cat[0x10e]&0x0c)<<14);
    printf("DFS $.TUBEPRO: length=%u start=%u load=%05X reads=%u writes=%u\n",size,start,load_addr,reads,writes);
    assert(size==program_size && (load_addr&0xffff)==program_address);
    assert(start>=2 && start+(size+255)/256<=800);
    assert(fseek(disk,start*256,SEEK_SET)==0);assert(fread(payload,1,size,disk)==size);
    assert(!memcmp(payload,saved_program,size));
    assert(writes>=4);
    puts("PASS: SAVE produced an exact tokenized BASIC file in the DFS image");
}
static void erase_program(void) {
    type_line("NEW");
    /* Retain BASIC's valid empty-program marker; poison all former content.
     * This proves LOAD cannot pass by reusing stale program bytes. */
    assert(memcmp(parasite.ram+program_address,saved_program,2)!=0);
    memset(parasite.ram+program_address+2,0xa5,program_size-2);
    assert(memcmp(parasite.ram+program_address,saved_program,program_size));
    puts("PASS: NEW plus poisoned old program memory prevents stale-RAM success");
}
static void load_and_run(const char *phase) {
    unsigned reads_before=reads,writes_before=writes;
    clear_output();type_line("LOAD\"TUBEPRO\"");run(1000000);
    printf("%s LOAD output:\n%s\n",phase,output);
    assert(!memcmp(parasite.ram+program_address,saved_program,program_size));
    assert(reads>reads_before && writes==writes_before);
    printf("PASS: %s LOAD restored every one of %u program bytes through disk reads\n",phase,program_size);
    unsigned long before=basic_instructions;
    clear_output();type_line("RUN");run(1000000);
    printf("%s RUN output:\n%s\n",phase,output);
    assert(strstr(output,"RESTORED PROGRAM OK55"));assert(!strstr(output,"FAIL"));
    assert(screen_contains("RESTORED PROGRAM OK55"));
    assert(basic_instructions>before+100);
    printf("PASS: %s RUN executes the restored program on the parasite and computes 55\n",phase);
}
int main(void) {
    setbuf(stdout,NULL);
    load("rom/os12.rom",os,sizeof(os));load("rom/basic2.rom",basic,sizeof(basic));
    load("rom/dfs1770.rom",dfs,sizeof(dfs));load("rom/tube6502.rom",boot,sizeof(boot));
    bbc_machine_init(&host,os,sizeof(os),basic,sizeof(basic));
    bbc_machine_load_sideways_rom(&host,dfs,sizeof(dfs),14);
    bbc_tube_init(&tube);assert(bbc_second_processor_init(&parasite,&tube,boot,sizeof(boot)));
    host.tube=&tube;
    bbc_memory_set_range_callbacks(host.mem,0xfee0,32,bbc_tube_host_read,bbc_tube_host_write,&tube);
    /* Use a separate disposable image; the BASIC I/O fixture is untouched. */
    unsigned char blank[256]={0};
    disk=fopen(image_path,"w+b");assert(disk);
    for(unsigned i=0;i<800;i++) assert(fwrite(blank,1,256,disk)==256);
    memcpy(blank,"SAVETEST",8);rewind(disk);assert(fwrite(blank,1,256,disk)==256);
    memset(blank,0,256);blank[6]=3;blank[7]=0x20;
    assert(fwrite(blank,1,256,disk)==256);assert(fflush(disk)==0);
    bbc_machine_mount_disk(&host,0,disk_read,disk_write,disk_seek,NULL);
    bbc_machine_reset(&host);run(4000000);
    assert(!parasite.rom_enabled && strstr(output,"BASIC"));
    FILE *source=fopen("tests/tube_save_load.bas","r");assert(source);
    char line[256];
    while(fgets(line,sizeof(line),source)) {
        line[strcspn(line,"\r\n")]=0;if(*line) type_line(line);
    }
    fclose(source);capture_program();
    clear_output();type_line("SAVE\"TUBEPRO\"");run(1000000);
    printf("SAVE output:\n%s\n",output);verify_saved_program();
    erase_program();load_and_run("Before BREAK");
    clear_output();unsigned epoch=tube.reset_epoch;
    bbc_machine_break(&host,false);run(4000000);
    printf("BREAK boot output:\n%s\n",output);
    assert(tube.reset_epoch!=epoch && parasite.reset_epoch==tube.reset_epoch);
    assert(!parasite.rom_enabled && strstr(output,"Acorn TUBE 6502 64K") && strstr(output,"BASIC"));
    puts("PASS: BREAK resets host, Tube and parasite back to BASIC");
    assert(fclose(disk)==0);disk=fopen(image_path,"r+b");assert(disk);
    puts("Reopened the same saved disk image after BREAK; no fixture reinitialization");
    verify_saved_program();erase_program();load_and_run("After BREAK");
    verify_saved_program();screen_dump();snapshot();
    puts("PASS: SAVE -> NEW/poison -> LOAD -> RUN -> BREAK -> reopen disk -> NEW/poison -> LOAD -> RUN");
    assert(fclose(disk)==0);bbc_second_processor_destroy(&parasite);
    bbc_cpu_destroy(host.cpu);bbc_memory_destroy(host.mem);return 0;
}
