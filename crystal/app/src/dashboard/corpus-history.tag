<corpus-history class="corpus-history">
    <div class="content" tabindex="0">
        <table if={list.length} class="table material-table highlight">
            <thead>
                <tr>
                    <th scope="col"><span class="visually-hidden">{_("corpusName")}</span></th>
                    <th scope="col"><span class="visually-hidden">{_("language")}</span></th>
                    <th scope="col"><span class="visually-hidden">{_("corpusSize")}</span></th>
                    <th scope="col"><span class="visually-hidden">{_("delete")}</span></th>
                </tr>
            </thead>
            <tbody class="noBorder">
                <tr each={corpus in list} key={corpus.name} role="button" tabindex="0" onclick={onCorpusChange} onkeydown={onCorpusKey}>
                    <td>{corpus.name}</td>
                    <td class="hide-on-small-only">{corpus.language}</td>
                    <td class="size hide-on-small-only">{getCorpSize(corpus)}</td>
                    <td class="size hide-on-small-only">
                        <button type="button" 
                                class='delete iconButton btn-flat btn-floating hide-on-small-only tooltipped'
                                data-tooltip={_("removeCorpusFromList")}
                                onclick={onCorpusDeleteClick}>
                            <i class='material-icons notranslate' aria-hidden="true">delete</i>
                            <span class="visually-hidden">{_("delete")}</span>
                        </button>
                    </td>
                </tr>
            </tbody>
        </table>
    </div>
    <span if={!list.length}>
        {_("nothingHere")}
    </span>

    <script>
        require("./corpus-history.scss")
        const {UserDataStore} = require("core/UserDataStore.js")
        const {AppStore} = require("core/AppStore.js")

        this.mixin("tooltip-mixin")

        getCorpSize(corpus){
            return corpus.size > 0 ? window.Formatter.num(corpus.size) : "-"
        }

        refreshAttributes(){
            let corpusHistory = UserDataStore.get("corpora")
            this.list = []
            if(AppStore.get("corpusListLoaded")){
                this.list = corpusHistory
                    .filter(corpus => !!AppStore.getCorpusByCorpname(corpus.corpname))
                    .map(corpus => ({
                        corpname: corpus.corpname,
                        name: corpus.name,
                        language: corpus.language,
                        size: corpus.size,
                        favourite: corpus.favourite
                    }))
                    .reverse()
            }
        }
        this.refreshAttributes()

        onCorpusChange(evt){
            AppStore.checkAndChangeCorpus(evt.item.corpus.corpname)
            window.scrollTo(0, 0)
        }

        onCorpusDeleteClick(evt){
            evt.preventUpdate = true
            evt.stopPropagation()
            UserDataStore.removeCorpusFromHistory(evt.item.corpus.corpname)
        }

        this.on("update", this.refreshAttributes)

        this.on("mount", () => {
            UserDataStore.on("corporaChange", this.update)
            AppStore.on("corpusListChanged", this.update)
        })

        this.on("unmount", () => {
            UserDataStore.off("corporaChange", this.update)
            AppStore.off("corpusListChanged", this.update)
        })

        onCorpusKey(e) {
            if (e.key === 'Enter' || e.key === ' ') {
                e.preventDefault();
                this.onCorpusChange(e);
            }
        }
        
    </script>

    <style>

    </style>
</corpus-history>
