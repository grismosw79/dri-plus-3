/* T2 executable SHA-256 reader, retained without the Frosty launcher. */
static int hash_file(const wchar_t *path,char out[65]) {
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(f==INVALID_HANDLE_VALUE) return 0;
    BCRYPT_ALG_HANDLE alg=0;BCRYPT_HASH_HANDLE hash=0;unsigned char digest[32];DWORD n;int ok=0;
    unsigned char *buffer=HeapAlloc(GetProcessHeap(),0,1024*1024);
    if(!buffer) goto done;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,0,0)<0) goto done;
    if(BCryptCreateHash(alg,&hash,0,0,0,0,0)<0) goto done;
    for(;;) { if(!ReadFile(f,buffer,1024*1024,&n,0)) goto done;if(!n) break;
        if(BCryptHashData(hash,buffer,n,0)<0) goto done; }
    if(BCryptFinishHash(hash,digest,32,0)<0) goto done;
    for(int j=0;j<32;j++) sprintf(out+j*2,"%02x",digest[j]);out[64]=0;ok=1;
done:
    if(hash) BCryptDestroyHash(hash);if(alg) BCryptCloseAlgorithmProvider(alg,0);
    if(buffer) HeapFree(GetProcessHeap(),0,buffer);CloseHandle(f);return ok;
}
